-- PostgreSQL DDL schema for PhoneBook coursework (Task 2)
-- Supports all required contact fields and an arbitrary number of typed phone numbers (1:N).

CREATE TABLE IF NOT EXISTS contacts (
    id           BIGSERIAL PRIMARY KEY,
    first_name   VARCHAR(100) NOT NULL,
    last_name    VARCHAR(100) NOT NULL,
    middle_name  VARCHAR(100) NOT NULL DEFAULT '',
    address      TEXT         NOT NULL DEFAULT '',
    birth_date   DATE         NULL CHECK (birth_date IS NULL OR birth_date < CURRENT_DATE),
    email        VARCHAR(255) NOT NULL
);

CREATE TABLE IF NOT EXISTS phone_numbers (
    id            BIGSERIAL PRIMARY KEY,
    contact_id    BIGINT      NOT NULL REFERENCES contacts(id) ON DELETE CASCADE,
    phone_type    VARCHAR(16) NOT NULL CHECK (phone_type IN ('work', 'home', 'service')),
    phone_number  VARCHAR(32) NOT NULL
);

CREATE INDEX IF NOT EXISTS idx_contacts_name
    ON contacts (last_name, first_name, middle_name);

CREATE INDEX IF NOT EXISTS idx_contacts_email
    ON contacts (email);

CREATE INDEX IF NOT EXISTS idx_phone_numbers_contact_id
    ON phone_numbers (contact_id);

CREATE INDEX IF NOT EXISTS idx_phone_numbers_number
    ON phone_numbers (phone_number);
