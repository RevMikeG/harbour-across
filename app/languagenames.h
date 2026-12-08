// SPDX-License-Identifier: MPL-2.0
//
// Copyright (c) 2026 Mike Green and contributors.
//
// This Source Code Form is subject to the terms of the Mozilla
// Public License, v. 2.0. If a copy of the MPL was not distributed
// with this file, You can obtain one at https://mozilla.org/MPL/2.0/.

#pragma once
#include <QString>
#include <QMap>
#include <QLocale>
#include <QRegularExpression>

namespace LanguageNames {
inline QString known(QString code) {
    code=code.trimmed().toLower().replace('_','-');
    static const QMap<QString,QString> aliases={
        {"iw","he"},{"in","id"},{"ji","yi"},{"jw","jv"},
        {"eng","en"},{"deu","de"},{"ger","de"},{"fra","fr"},{"fre","fr"},
        {"chi_sim","zh-hans"},{"chi_tra","zh-hant"},{"chi-sim","zh-hans"},{"chi-tra","zh-hant"},
        {"zho","zh"},{"cmn","zh"},{"zh-cn","zh-hans"},{"zh-tw","zh-hant"},
        {"scc","sr"},{"gre","el"},{"ell","el"},{"nor","no"}
    };
    code=aliases.value(code,code);
    static const QMap<QString,QString> names={
        {"af", QString::fromUtf8("Afrikaans")},
        {"am", QString::fromUtf8("Amharic")},
        {"ar", QString::fromUtf8("Arabic")},
        {"as", QString::fromUtf8("Assamese")},
        {"ast", QString::fromUtf8("Asturian")},
        {"az", QString::fromUtf8("Azerbaijani")},
        {"ba", QString::fromUtf8("Bashkir")},
        {"be", QString::fromUtf8("Belarusian")},
        {"bg", QString::fromUtf8("Bulgarian")},
        {"bn", QString::fromUtf8("Bengali")},
        {"br", QString::fromUtf8("Breton")},
        {"bs", QString::fromUtf8("Bosnian")},
        {"ca", QString::fromUtf8("Catalan")},
        {"ceb", QString::fromUtf8("Cebuano")},
        {"cs", QString::fromUtf8("Czech")},
        {"cy", QString::fromUtf8("Welsh")},
        {"da", QString::fromUtf8("Danish")},
        {"de", QString::fromUtf8("German")},
        {"el", QString::fromUtf8("Greek")},
        {"en", QString::fromUtf8("English")},
        {"es", QString::fromUtf8("Spanish")},
        {"et", QString::fromUtf8("Estonian")},
        {"eu", QString::fromUtf8("Basque")},
        {"fa", QString::fromUtf8("Persian")},
        {"ff", QString::fromUtf8("Fulah")},
        {"fi", QString::fromUtf8("Finnish")},
        {"fil", QString::fromUtf8("Filipino")},
        {"fo", QString::fromUtf8("Faroese")},
        {"fr", QString::fromUtf8("French")},
        {"fy", QString::fromUtf8("West Frisian")},
        {"ga", QString::fromUtf8("Irish")},
        {"gd", QString::fromUtf8("Scottish Gaelic")},
        {"gl", QString::fromUtf8("Galician")},
        {"gu", QString::fromUtf8("Gujarati")},
        {"ha", QString::fromUtf8("Hausa")},
        {"haw", QString::fromUtf8("Hawaiian")},
        {"he", QString::fromUtf8("Hebrew")},
        {"hi", QString::fromUtf8("Hindi")},
        {"hr", QString::fromUtf8("Croatian")},
        {"ht", QString::fromUtf8("Haitian Creole")},
        {"hu", QString::fromUtf8("Hungarian")},
        {"hy", QString::fromUtf8("Armenian")},
        {"id", QString::fromUtf8("Indonesian")},
        {"ig", QString::fromUtf8("Igbo")},
        {"ilo", QString::fromUtf8("Ilocano")},
        {"is", QString::fromUtf8("Icelandic")},
        {"it", QString::fromUtf8("Italian")},
        {"ja", QString::fromUtf8("Japanese")},
        {"jv", QString::fromUtf8("Javanese")},
        {"ka", QString::fromUtf8("Georgian")},
        {"kk", QString::fromUtf8("Kazakh")},
        {"km", QString::fromUtf8("Khmer")},
        {"kn", QString::fromUtf8("Kannada")},
        {"ko", QString::fromUtf8("Korean")},
        {"ku", QString::fromUtf8("Kurdish")},
        {"ky", QString::fromUtf8("Kyrgyz")},
        {"la", QString::fromUtf8("Latin")},
        {"lb", QString::fromUtf8("Luxembourgish")},
        {"lg", QString::fromUtf8("Ganda")},
        {"ln", QString::fromUtf8("Lingala")},
        {"lo", QString::fromUtf8("Lao")},
        {"lt", QString::fromUtf8("Lithuanian")},
        {"lv", QString::fromUtf8("Latvian")},
        {"mg", QString::fromUtf8("Malagasy")},
        {"mi", QString::fromUtf8("Māori")},
        {"mk", QString::fromUtf8("Macedonian")},
        {"ml", QString::fromUtf8("Malayalam")},
        {"mn", QString::fromUtf8("Mongolian")},
        {"mr", QString::fromUtf8("Marathi")},
        {"ms", QString::fromUtf8("Malay")},
        {"mt", QString::fromUtf8("Maltese")},
        {"my", QString::fromUtf8("Burmese")},
        {"nb", QString::fromUtf8("Norwegian Bokmål")},
        {"ne", QString::fromUtf8("Nepali")},
        {"nl", QString::fromUtf8("Dutch")},
        {"nn", QString::fromUtf8("Norwegian Nynorsk")},
        {"no", QString::fromUtf8("Norwegian")},
        {"ns", QString::fromUtf8("Northern Sotho")},
        {"nso", QString::fromUtf8("Northern Sotho")},
        {"oc", QString::fromUtf8("Occitan")},
        {"or", QString::fromUtf8("Odia")},
        {"pa", QString::fromUtf8("Punjabi")},
        {"pl", QString::fromUtf8("Polish")},
        {"ps", QString::fromUtf8("Pashto")},
        {"pt", QString::fromUtf8("Portuguese")},
        {"ro", QString::fromUtf8("Romanian")},
        {"ru", QString::fromUtf8("Russian")},
        {"sa", QString::fromUtf8("Sanskrit")},
        {"sd", QString::fromUtf8("Sindhi")},
        {"si", QString::fromUtf8("Sinhala")},
        {"sk", QString::fromUtf8("Slovak")},
        {"sl", QString::fromUtf8("Slovenian")},
        {"sn", QString::fromUtf8("Shona")},
        {"so", QString::fromUtf8("Somali")},
        {"sq", QString::fromUtf8("Albanian")},
        {"sr", QString::fromUtf8("Serbian")},
        {"ss", QString::fromUtf8("Swati")},
        {"su", QString::fromUtf8("Sundanese")},
        {"sv", QString::fromUtf8("Swedish")},
        {"sw", QString::fromUtf8("Swahili")},
        {"ta", QString::fromUtf8("Tamil")},
        {"te", QString::fromUtf8("Telugu")},
        {"tg", QString::fromUtf8("Tajik")},
        {"th", QString::fromUtf8("Thai")},
        {"tk", QString::fromUtf8("Turkmen")},
        {"tl", QString::fromUtf8("Tagalog")},
        {"tn", QString::fromUtf8("Tswana")},
        {"tr", QString::fromUtf8("Turkish")},
        {"tt", QString::fromUtf8("Tatar")},
        {"uk", QString::fromUtf8("Ukrainian")},
        {"ur", QString::fromUtf8("Urdu")},
        {"uz", QString::fromUtf8("Uzbek")},
        {"vi", QString::fromUtf8("Vietnamese")},
        {"wo", QString::fromUtf8("Wolof")},
        {"xh", QString::fromUtf8("Xhosa")},
        {"yi", QString::fromUtf8("Yiddish")},
        {"yo", QString::fromUtf8("Yoruba")},
        {"yue", QString::fromUtf8("Cantonese")},
        {"zh", QString::fromUtf8("Chinese")},
        {"zu", QString::fromUtf8("Zulu")},
        {"bo", QString::fromUtf8("Tibetan")},
        {"ace", QString::fromUtf8("Acehnese")},
        {"ak", QString::fromUtf8("Akan")},
        {"ay", QString::fromUtf8("Aymara")},
        {"bm", QString::fromUtf8("Bambara")},
        {"crh", QString::fromUtf8("Crimean Tatar")},
        {"dv", QString::fromUtf8("Dhivehi")},
        {"eo", QString::fromUtf8("Esperanto")},
        {"gn", QString::fromUtf8("Guarani")},
        {"kab", QString::fromUtf8("Kabyle")},
        {"kok", QString::fromUtf8("Konkani")},
        {"lij", QString::fromUtf8("Ligurian")},
        {"lmo", QString::fromUtf8("Lombard")},
        {"mai", QString::fromUtf8("Maithili")},
        {"mni", QString::fromUtf8("Manipuri")},
        {"nah", QString::fromUtf8("Nahuatl")},
        {"pap", QString::fromUtf8("Papiamento")},
        {"qu", QString::fromUtf8("Quechua")},
        {"rm", QString::fromUtf8("Romansh")},
        {"rw", QString::fromUtf8("Kinyarwanda")},
        {"sc", QString::fromUtf8("Sardinian")},
        {"scn", QString::fromUtf8("Sicilian")},
        {"st", QString::fromUtf8("Southern Sotho")},
        {"szl", QString::fromUtf8("Silesian")},
        {"ti", QString::fromUtf8("Tigrinya")},
        {"ts", QString::fromUtf8("Tsonga")},
        {"ug", QString::fromUtf8("Uyghur")},
        {"vec", QString::fromUtf8("Venetian")},
        {"wa", QString::fromUtf8("Walloon")},
        {"war", QString::fromUtf8("Waray")},
        {"zea", QString::fromUtf8("Zeelandic")},
        {"zgh", QString::fromUtf8("Standard Moroccan Tamazight")},
        {"zh-hans", QString::fromUtf8("Chinese (Simplified)")},
        {"zh-hant", QString::fromUtf8("Chinese (Traditional)")},
        {"sr-latn", QString::fromUtf8("Serbian (Latin)")},
        {"sr-cyrl", QString::fromUtf8("Serbian (Cyrillic)")},
        {"pt-br", QString::fromUtf8("Portuguese (Brazil)")},
        {"pt-pt", QString::fromUtf8("Portuguese (Portugal)")},
        {"en-gb", QString::fromUtf8("English (United Kingdom)")},
        {"en-us", QString::fromUtf8("English (United States)")}
    };
    if(names.contains(code)) return names.value(code);
    QLocale locale(code);
    if(locale.language()!=QLocale::C && !code.contains('-'))
        return QLocale::languageToString(locale.language());
    return {};
}
inline QString display(const QString &code, const QString &upstream=QString()) {
    QString name=known(code);
    if(!name.isEmpty()) return name;
    const QString supplied=upstream.trimmed();
    if(!supplied.isEmpty() && supplied.compare(code,Qt::CaseInsensitive)!=0
       && !QRegularExpression("^[a-zA-Z]{2,3}([_-][a-zA-Z0-9]{2,8})*$").match(supplied).hasMatch())
        return supplied;
    return QStringLiteral("Unrecognised language (%1)").arg(code);
}
inline QString regional(const QString &code) {
    QString normal=code;
    normal.replace('_','-');
    const QString base=normal.section('-',0,0);
    const QString name=display(base);
    const QLocale locale(code);
    if(locale.language()==QLocale::C || !normal.contains('-')) return display(code);
    return name+" ("+QLocale::countryToString(locale.country())+")";
}
}
