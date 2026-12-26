#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/adt/rfc_system_check.hpp>

using erpl_adt::CheckRfcSystemId;

TEST_CASE("RFC system check: no expected system ID accepts any server", "[rfc][message-server]") {
    CHECK_FALSE(CheckRfcSystemId("", "A4H").has_value());
    CHECK_FALSE(CheckRfcSystemId("", "").has_value());
}

TEST_CASE("RFC system check: the reported system ID must match", "[rfc][message-server]") {
    CHECK_FALSE(CheckRfcSystemId("A4H", "A4H").has_value());
    CHECK_FALSE(CheckRfcSystemId("A4H", "A4H      ").has_value());  // SDK pads the field
    CHECK_FALSE(CheckRfcSystemId("a4h", "A4H").has_value());
}

TEST_CASE("RFC system check: a different or missing system ID is refused", "[rfc][message-server]") {
    const auto other = CheckRfcSystemId("A4H", "PRD");
    REQUIRE(other.has_value());
    CHECK(*other == "Message server selected system PRD, expected A4H");

    const auto missing = CheckRfcSystemId("A4H", "");
    REQUIRE(missing.has_value());
    CHECK(*missing == "RFC server did not report its system ID, expected A4H");
}
