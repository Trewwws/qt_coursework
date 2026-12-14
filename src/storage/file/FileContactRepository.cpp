#include "storage/file/FileContactRepository.hpp"

#include "core/Json.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace phonebook::storage {

namespace {

std::string readRequiredString(const core::JsonValue::Object& obj, const std::string& key) {
    const auto it = obj.find(key);
    if (it == obj.end() || !it->second.isString()) {
        throw std::runtime_error("Missing or invalid string field '" + key + "' in contact JSON");
    }
    return it->second.asString();
}

std::string readOptionalString(const core::JsonValue::Object& obj, const std::string& key) {
    const auto it = obj.find(key);
    if (it == obj.end() || it->second.isNull()) {
        return {};
    }
    if (!it->second.isString()) {
        throw std::runtime_error("Invalid string field '" + key + "' in contact JSON");
    }
    return it->second.asString();
}

std::optional<core::Date> readOptionalDate(const core::JsonValue::Object& obj, const std::string& key) {
    const auto it = obj.find(key);
    if (it == obj.end() || it->second.isNull()) {
        return std::nullopt;
    }
    if (!it->second.isString()) {
        throw std::runtime_error("Invalid birthDate field type in contact JSON");
    }
    const std::string& raw = it->second.asString();
    if (raw.empty()) {
        return std::nullopt;
    }
    if (auto iso = core::Date::fromIsoString(raw); iso.has_value()) {
        return iso;
    }
    if (auto dmy = core::Date::fromString(raw); dmy.has_value()) {
        return dmy;
    }
    throw std::runtime_error("Invalid birthDate value '" + raw + "' in contact JSON");
}

core::Contact deserializeContact(const core::JsonValue& val) {
    if (!val.isObject()) {
        throw std::runtime_error("Each contact entry in JSON must be an object");
    }
    const auto& obj = val.asObject();

    const auto idIt = obj.find("id");
    if (idIt == obj.end() || !idIt->second.isInt64() || idIt->second.asInt64() <= 0) {
        throw std::runtime_error("Contact 'id' must be a positive integer");
    }

    core::Contact contact;
    contact.id = static_cast<std::uint64_t>(idIt->second.asInt64());
    contact.firstName = readRequiredString(obj, "firstName");
    contact.lastName = readRequiredString(obj, "lastName");
    contact.middleName = readOptionalString(obj, "middleName");
    contact.address = readOptionalString(obj, "address");
    contact.birthDate = readOptionalDate(obj, "birthDate");
    contact.email = readRequiredString(obj, "email");

    const auto phonesIt = obj.find("phones");
    if (phonesIt == obj.end() || !phonesIt->second.isArray()) {
        throw std::runtime_error("Contact 'phones' must be an array");
    }
    for (const auto& phoneVal : phonesIt->second.asArray()) {
        if (!phoneVal.isObject()) {
            throw std::runtime_error("Each phone entry must be an object");
        }
        const auto& phoneObj = phoneVal.asObject();
        const std::string typeStr = readRequiredString(phoneObj, "type");
        const auto phoneType = core::phoneTypeFromString(typeStr);
        if (!phoneType.has_value()) {
            throw std::runtime_error("Unknown phone type '" + typeStr + "' in contact JSON");
        }
        const std::string number = readRequiredString(phoneObj, "number");
        contact.phones.push_back(core::PhoneNumber{*phoneType, number});
    }

    return contact;
}

core::JsonValue serializeContact(const core::Contact& contact) {
    core::JsonValue::Array phonesArr;
    phonesArr.reserve(contact.phones.size());
    for (const auto& phone : contact.phones) {
        core::JsonValue::Object phoneObj;
        phoneObj["type"] = core::JsonValue(core::phoneTypeToString(phone.type));
        phoneObj["number"] = core::JsonValue(phone.number);
        phonesArr.emplace_back(std::move(phoneObj));
    }

    core::JsonValue::Object obj;
    obj["id"] = core::JsonValue(contact.id);
    obj["firstName"] = core::JsonValue(contact.firstName);
    obj["lastName"] = core::JsonValue(contact.lastName);
    obj["middleName"] = core::JsonValue(contact.middleName);
    obj["address"] = core::JsonValue(contact.address);
    obj["birthDate"] = contact.birthDate.has_value()
        ? core::JsonValue(contact.birthDate->toIsoString())
        : core::JsonValue(nullptr);
    obj["email"] = core::JsonValue(contact.email);
    obj["phones"] = core::JsonValue(std::move(phonesArr));
    return core::JsonValue(std::move(obj));
}

}

FileContactRepository::FileContactRepository(std::string filePath)
    : filePath_(std::move(filePath)) {
    if (filePath_.empty()) {
        throw std::invalid_argument("FileContactRepository requires a non-empty file path");
    }
    loadFromFile();
}

std::vector<core::Contact> FileContactRepository::getAll() const {
    return cache_;
}

std::optional<core::Contact> FileContactRepository::getById(std::uint64_t id) const {
    const auto it = std::find_if(cache_.begin(), cache_.end(), [id](const core::Contact& c) {
        return c.id == id;
    });
    if (it == cache_.end()) {
        return std::nullopt;
    }
    return *it;
}

core::Contact FileContactRepository::add(const core::Contact& contact) {
    core::Contact stored = contact;
    const std::uint64_t previousNextId = nextId_;
    stored.id = nextId_++;
    cache_.push_back(stored);

    try {
        saveToFile();
    } catch (...) {
        cache_.pop_back();
        nextId_ = previousNextId;
        throw;
    }
    return stored;
}

bool FileContactRepository::update(const core::Contact& contact) {
    const auto it = std::find_if(cache_.begin(), cache_.end(), [&contact](const core::Contact& c) {
        return c.id == contact.id;
    });
    if (it == cache_.end()) {
        return false;
    }

    core::Contact backup = *it;
    *it = contact;
    try {
        saveToFile();
    } catch (...) {
        *it = std::move(backup);
        throw;
    }
    return true;
}

bool FileContactRepository::remove(std::uint64_t id) {
    const auto it = std::find_if(cache_.begin(), cache_.end(), [id](const core::Contact& c) {
        return c.id == id;
    });
    if (it == cache_.end()) {
        return false;
    }

    const auto index = static_cast<std::size_t>(std::distance(cache_.begin(), it));
    core::Contact backup = std::move(*it);
    cache_.erase(it);

    try {
        saveToFile();
    } catch (...) {
        cache_.insert(cache_.begin() + static_cast<std::ptrdiff_t>(index), std::move(backup));
        throw;
    }
    return true;
}

const std::string& FileContactRepository::filePath() const {
    return filePath_;
}

void FileContactRepository::loadFromFile() {
    namespace fs = std::filesystem;

    const fs::path path(filePath_);
    if (!fs::exists(path)) {
        cache_.clear();
        nextId_ = 1;
        return;
    }

    std::ifstream ifs(path, std::ios::binary);
    if (!ifs.is_open()) {
        throw std::runtime_error("Failed to open contacts file for reading: " + filePath_);
    }

    std::ostringstream buffer;
    buffer << ifs.rdbuf();
    if (ifs.bad()) {
        throw std::runtime_error("Failed while reading contacts file: " + filePath_);
    }

    const core::JsonValue root = core::JsonValue::parse(buffer.str());
    if (!root.isObject()) {
        throw std::runtime_error("Contacts file root must be a JSON object: " + filePath_);
    }

    const core::JsonValue* contactsVal = root.find("contacts");
    if (contactsVal == nullptr || !contactsVal->isArray()) {
        throw std::runtime_error("Contacts file must contain a 'contacts' array: " + filePath_);
    }

    std::vector<core::Contact> loaded;
    std::set<std::uint64_t> seenIds;
    std::uint64_t maxId = 0;

    for (const auto& item : contactsVal->asArray()) {
        core::Contact contact = deserializeContact(item);
        if (!seenIds.insert(contact.id).second) {
            throw std::runtime_error("Duplicate contact id " + std::to_string(contact.id) +
                                     " in contacts file: " + filePath_);
        }
        maxId = std::max(maxId, contact.id);
        loaded.push_back(std::move(contact));
    }

    std::uint64_t parsedNextId = maxId + 1;
    if (const core::JsonValue* nextIdVal = root.find("nextId"); nextIdVal != nullptr) {
        if (!nextIdVal->isInt64() || nextIdVal->asInt64() <= 0) {
            throw std::runtime_error("Invalid 'nextId' field in contacts file: " + filePath_);
        }
        parsedNextId = std::max(parsedNextId, static_cast<std::uint64_t>(nextIdVal->asInt64()));
    }

    cache_ = std::move(loaded);
    nextId_ = parsedNextId;
}

void FileContactRepository::saveToFile() const {
    namespace fs = std::filesystem;

    const fs::path targetPath(filePath_);
    const fs::path parentDir = targetPath.parent_path();
    if (!parentDir.empty()) {
        std::error_code ec;
        fs::create_directories(parentDir, ec);
        if (ec) {
            throw std::runtime_error("Failed to create directory '" + parentDir.string() +
                                     "': " + ec.message());
        }
    }

    core::JsonValue::Array contactsArr;
    contactsArr.reserve(cache_.size());
    for (const auto& contact : cache_) {
        contactsArr.push_back(serializeContact(contact));
    }

    core::JsonValue::Object root;
    root["nextId"] = core::JsonValue(nextId_);
    root["contacts"] = core::JsonValue(std::move(contactsArr));
    const std::string payload = core::JsonValue(std::move(root)).dump(2) + "\n";

    const fs::path tempPath(filePath_ + ".tmp");
    try {
        {
            std::ofstream ofs(tempPath, std::ios::binary | std::ios::trunc);
            if (!ofs.is_open()) {
                throw std::runtime_error("Failed to open temporary file for writing: " +
                                         tempPath.string());
            }
            ofs.write(payload.data(), static_cast<std::streamsize>(payload.size()));
            ofs.flush();
            if (!ofs.good()) {
                throw std::runtime_error("Failed while writing temporary file: " +
                                         tempPath.string());
            }
        }

        std::error_code ec;
        fs::rename(tempPath, targetPath, ec);
        if (ec) {
            throw std::runtime_error("Failed to replace contacts file '" + filePath_ +
                                     "': " + ec.message());
        }
    } catch (...) {
        std::error_code cleanupEc;
        fs::remove(tempPath, cleanupEc);
        throw;
    }
}

}
