#include "semver.h"

#include <QRegularExpression>

namespace vibe {

namespace {

const QRegularExpression &semverPattern()
{
    static const QRegularExpression pattern(QStringLiteral(
        R"(^(0|[1-9]\d*)\.(0|[1-9]\d*)\.(0|[1-9]\d*)(?:-((?:0|[1-9]\d*|\d*[A-Za-z-][0-9A-Za-z-]*)(?:\.(?:0|[1-9]\d*|\d*[A-Za-z-][0-9A-Za-z-]*))*))?(?:\+[0-9A-Za-z-]+(?:\.[0-9A-Za-z-]+)*)?$)"));
    return pattern;
}

bool isNumericIdentifier(const QString &id)
{
    if (id.isEmpty()) {
        return false;
    }
    for (const QChar c : id) {
        if (!c.isDigit()) {
            return false;
        }
    }
    return true;
}

int compareIntegers(int a, int b)
{
    return a < b ? -1 : (a > b ? 1 : 0);
}

int compareIdentifiers(const QString &a, const QString &b)
{
    const bool aNumeric = isNumericIdentifier(a);
    const bool bNumeric = isNumericIdentifier(b);
    if (aNumeric && bNumeric) {
        // Valid SemVer identifiers have no leading zeros, so length then lexical order is numeric order.
        if (a.size() != b.size()) {
            return a.size() < b.size() ? -1 : 1;
        }
        return a < b ? -1 : (a > b ? 1 : 0);
    }
    if (aNumeric != bNumeric) {
        return aNumeric ? -1 : 1;
    }
    return a < b ? -1 : (a > b ? 1 : 0);
}

}  // namespace

std::optional<SemVer> parseSemVer(const QString &text)
{
    const QRegularExpressionMatch match = semverPattern().match(text);
    if (!match.hasMatch()) {
        return std::nullopt;
    }

    SemVer version;
    version.major = match.captured(1).toInt();
    version.minor = match.captured(2).toInt();
    version.patch = match.captured(3).toInt();
    if (match.hasCaptured(4) && !match.captured(4).isEmpty()) {
        version.prerelease = match.captured(4).split(QLatin1Char('.'));
    }
    return version;
}

int compareSemVer(const SemVer &a, const SemVer &b)
{
    if (const int c = compareIntegers(a.major, b.major)) {
        return c;
    }
    if (const int c = compareIntegers(a.minor, b.minor)) {
        return c;
    }
    if (const int c = compareIntegers(a.patch, b.patch)) {
        return c;
    }

    // A version without pre-release has higher precedence than one with it.
    if (a.prerelease.isEmpty() && b.prerelease.isEmpty()) {
        return 0;
    }
    if (a.prerelease.isEmpty()) {
        return 1;
    }
    if (b.prerelease.isEmpty()) {
        return -1;
    }

    const int count = qMin(a.prerelease.size(), b.prerelease.size());
    for (int i = 0; i < count; ++i) {
        if (const int c = compareIdentifiers(a.prerelease.at(i), b.prerelease.at(i))) {
            return c;
        }
    }
    return compareIntegers(a.prerelease.size(), b.prerelease.size());
}

std::optional<int> compareVersionStrings(const QString &a, const QString &b)
{
    const auto parsedA = parseSemVer(a);
    const auto parsedB = parseSemVer(b);
    if (!parsedA || !parsedB) {
        return std::nullopt;
    }
    return compareSemVer(*parsedA, *parsedB);
}

}  // namespace vibe
