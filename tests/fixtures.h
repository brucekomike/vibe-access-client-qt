#pragma once

// JSON fixtures live outside the test sources because moc's lexer does not handle raw string literals with
// embedded quotes and parentheses.

inline constexpr char kBrandFullJson[] = R"JSON({
    "schemaVersion": 1,
    "name": "Example Software Center",
    "shortName": "Example",
    "vendor": "Example Corp",
    "description": "Install and keep Example products up to date.",
    "colors": {"primary": "#0A84FF", "accent": "#FF9F0A", "text": "#1D1D1F", "futureField": 1},
    "assets": {"logo": "https://cdn.example.com/brand/v1/assets/logo.svg", "icon": "javascript:alert(1)"},
    "endpoints": {"account": "https://account.example.com", "bucket": "vibe-access", "region": "cn-hangzhou"},
    "support": {"url": "https://example.com/support", "email": "support@example.com"}
})JSON";

inline constexpr char kBrandSchema2Json[] = R"JSON({"schemaVersion": 2, "colors": {"primary": "#000000"}})JSON";
inline constexpr char kBrandNoPrimaryJson[] = R"JSON({"schemaVersion": 1, "colors": {}})JSON";
inline constexpr char kBrandBadPrimaryJson[] = R"JSON({"schemaVersion": 1, "colors": {"primary": "blue"}})JSON";
inline constexpr char kBrandBadLengthJson[] = R"JSON({"schemaVersion": 1, "colors": {"primary": "#0A84FFAA"}})JSON";
