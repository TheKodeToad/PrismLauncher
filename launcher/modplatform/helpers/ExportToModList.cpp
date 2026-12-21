// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (c) 2023 Trial97 <alexandru.tripon97@gmail.com>
 *  Copyright (c) 2026 TheKodeToad <TheKodeToad@proton.me>
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */
#include "ExportToModList.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtAssert>

namespace ExportToModList {
namespace {
QString toHTML(const ResourceProps& mod, OptionalData extraData)
{
    auto modName = mod.name.toHtmlEscaped();
    if ((extraData & Url) != 0) {
        auto url = mod.homepage.toHtmlEscaped();
        if (!url.isEmpty()) {
            modName = QString("<a href=\"%1\">%2</a>").arg(url, modName);
        }
    }
    auto line = modName;
    if ((extraData & Version) != 0) {
        auto ver = mod.version;
        if (!ver.isEmpty()) {
            line += QString(" [%1]").arg(ver.toHtmlEscaped());
        }
    }
    if ((extraData & Authors) != 0 && !mod.authors.isEmpty()) {
        line += " by " + mod.authors.join(", ").toHtmlEscaped();
    }
    if ((extraData & FileName) != 0) {
        line += QString(" (%1)").arg(mod.fileName.toHtmlEscaped());
    }

    return QString("<li>%1</li>").arg(line);
}

QString toMarkdownEscaped(QString src)
{
    for (auto ch : "\\`*_{}[]<>()#+-.!|") {
        src.replace(ch, QString("\\%1").arg(ch));
    }
    return src;
}

QString toMarkdown(const ResourceProps& mod, OptionalData extraData)
{
    auto modName = toMarkdownEscaped(mod.name);
    if ((extraData & Url) != 0) {
        auto url = mod.homepage;
        if (!url.isEmpty()) {
            modName = QString("[%1](%2)").arg(modName, url);
        }
    }
    auto line = modName;
    if ((extraData & Version) != 0) {
        auto ver = toMarkdownEscaped(mod.version);
        if (!ver.isEmpty()) {
            line += QString(" [%1]").arg(ver);
        }
    }
    if ((extraData & Authors) != 0 && !mod.authors.isEmpty()) {
        line += " by " + toMarkdownEscaped(mod.authors.join(", "));
    }
    if ((extraData & FileName) != 0) {
        line += QString(" (%1)").arg(toMarkdownEscaped(mod.fileName));
    }
    return "- " + line;
}

QString toPlainTXT(const ResourceProps& mod, OptionalData extraData)
{
    auto modName = mod.name;

    auto line = modName;
    if ((extraData & Url) != 0) {
        auto url = mod.homepage;
        if (!url.isEmpty()) {
            line += QString(" (%1)").arg(url);
        }
    }
    if ((extraData & Version) != 0) {
        auto ver = mod.version;
        if (!ver.isEmpty()) {
            line += QString(" [%1]").arg(ver);
        }
    }
    if (((extraData & Authors) != 0) && !mod.authors.isEmpty()) {
        line += " by " + mod.authors.join(", ");
    }
    if ((extraData & FileName) != 0) {
        line += QString(" (%1)").arg(mod.fileName);
    }
    return line;
}

QJsonObject toJSON(const ResourceProps& mod, OptionalData extraData)
{
    auto modName = mod.name;
    QJsonObject line;
    line["name"] = modName;
    if ((extraData & Url) != 0) {
        auto url = mod.homepage;
        if (!url.isEmpty()) {
            line["url"] = url;
        }
    }
    if ((extraData & Version) != 0) {
        auto ver = mod.version;
        if (!ver.isEmpty()) {
            line["version"] = ver;
        }
    }
    if (((extraData & Authors) != 0) && !mod.authors.isEmpty()) {
        line["authors"] = QJsonArray::fromStringList(mod.authors);
    }
    if ((extraData & FileName) != 0) {
        line["filename"] = mod.fileName;
    }
    return line;
}

QString toCSV(const ResourceProps& mod, OptionalData extraData)
{
    QStringList data;
    auto modName = mod.name;

    data << modName;
    if ((extraData & Url) != 0) {
        data << mod.homepage;
    }
    if ((extraData & Version) != 0) {
        data << mod.version;
    }
    if ((extraData & Authors) != 0) {
        QString authors;
        if (mod.authors.length() == 1) {
            authors = mod.authors.back();
        } else if (mod.authors.length() > 1) {
            authors = QString("\"%1\"").arg(mod.authors.join(","));
        }
        data << authors;
    }
    if ((extraData & FileName) != 0) {
        data << mod.fileName;
    }
    return data.join(",");
}

QString join(const QStringList& lines, Formats format)
{
    switch (format) {
        case HTML:
            return QString("<html><body><ul>\n\t%1\n</ul></body></html>").arg(lines.join("\n\t"));
        case JSON:
            return "[\n\t" + lines.join(",\n\t") + "\n]";
        case MARKDOWN:
        case PLAINTXT:
        case CSV:
            return lines.join("\n");
        default: {
            Q_ASSERT_X(false, "ExportToModList::join", "Invalid format passed");
            break;
        }
    }
}
}  // namespace

ResourceProps ResourceProps::fromResource(const Resource& resource)
{
    return ResourceProps{
        .name = resource.name(),
        .homepage = resource.homepage(),
        .version = resource.version(),
        .fileName = resource.fileinfo().fileName(),
    };
}

ResourceProps ResourceProps::fromMod(const Mod& mod)
{
    ResourceProps resource = fromResource(mod);
    resource.authors = mod.authors();
    return resource;
}

QString ResourceProps::format(Formats format, OptionalData extraData) const
{
    switch (format) {
        case HTML:
            return toHTML(*this, extraData);
        case MARKDOWN:
            return toMarkdown(*this, extraData);
        case PLAINTXT:
            return toPlainTXT(*this, extraData);
        case JSON:
            return QJsonDocument(toJSON(*this, extraData)).toJson(QJsonDocument::Compact);
        case CSV:
            return toCSV(*this, extraData);
        default: {
            Q_ASSERT_X(false, "ResourceProps::format", "Invalid format passed");
            break;
        }
    }
}

QString exportToModList(const QList<Mod*>& mods, Formats format, OptionalData extraData)
{
    QStringList lines;
    lines.reserve(mods.count());

    for (const auto* mod : mods) {
        lines.append(ResourceProps::fromMod(*mod).format(format, extraData));
    }

    return join(lines, format);
}

QString exportToModList(const QList<Mod*>& mods, const QString& lineTemplate)
{
    QStringList lines;
    for (auto* mod : mods) {
        auto meta = mod->metadata();
        auto modName = mod->name();
        auto modID = mod->modId();
        auto url = mod->homepage();
        auto ver = mod->version();
        if (ver.isEmpty() && meta != nullptr) {
            ver = meta->version().toString();
        }
        auto authors = mod->authors().join(", ");
        auto filename = mod->fileinfo().fileName();
        lines << QString(lineTemplate)
                     .replace("{name}", modName)
                     .replace("{mod_id}", modID)
                     .replace("{url}", url)
                     .replace("{version}", ver)
                     .replace("{authors}", authors)
                     .replace("{filename}", filename);
    }
    return lines.join("\n");
}
}  // namespace ExportToModList
