#pragma once

#include <QString>
#include <QStringList>

#include <optional>

namespace vibe {

struct SemVer {
    int major = 0;
    int minor = 0;
    int patch = 0;
    QStringList prerelease;
};

std::optional<SemVer> parseSemVer(const QString &text);

// Returns -1, 0, or 1 following SemVer 2.0 precedence. Build metadata is ignored.
int compareSemVer(const SemVer &a, const SemVer &b);

// Returns std::nullopt if either string is not a valid SemVer.
std::optional<int> compareVersionStrings(const QString &a, const QString &b);

}  // namespace vibe
