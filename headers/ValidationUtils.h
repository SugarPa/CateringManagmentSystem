#pragma once

#include <QLineEdit>
#include <QRegularExpression>
#include <QString>

namespace ValidationUtils {

inline bool has_full_name(const QString& value) {
    return value.trimmed().split(QRegularExpression("\\s+"), Qt::SkipEmptyParts).size() >= 3;
}

inline bool is_valid_phone(const QString& value) {
    return QRegularExpression(R"(^\+375 \((25|29|33|44)\) \d{3} \d{2} \d{2}$)")
        .match(value.trimmed()).hasMatch();
}

inline bool is_valid_email(const QString& value) {
    return QRegularExpression(R"(^[^\s@]+@[^\s@]+\.[^\s@]+$)")
        .match(value.trimmed()).hasMatch();
}

inline bool valid_street(const QString& value) {
    const QString street = value.trimmed();
    return street.size() >= 3
        && QRegularExpression(R"([А-Яа-яЁёA-Za-z])").match(street).hasMatch()
        && !QRegularExpression(R"([<>])").match(street).hasMatch();
}

inline bool valid_house(const QString& value) {
    return QRegularExpression(R"(^\d+[А-Яа-яA-Za-z]?(?:/\d+)?(?:к\d+)?(?:-\d+)?$)")
        .match(value.trimmed()).hasMatch();
}

inline void install_phone_formatter(QLineEdit* edit) {
    edit->setPlaceholderText("+375 (33) 123 45 67");
    QObject::connect(edit, &QLineEdit::textEdited, edit, [edit](const QString& input) {
        QString digits;
        for (const QChar ch : input) {
            if (ch.isDigit()) digits += ch;
        }
        if (digits.startsWith("375")) digits.remove(0, 3);
        if (digits.size() > 9) digits = digits.left(9);

        QString formatted = "+375";
        if (!digits.isEmpty()) formatted += " (" + digits.left(2);
        if (digits.size() >= 2) formatted += ")";
        if (digits.size() > 2) formatted += " " + digits.mid(2, 3);
        if (digits.size() > 5) formatted += " " + digits.mid(5, 2);
        if (digits.size() > 7) formatted += " " + digits.mid(7, 2);

        edit->setText(formatted);
        edit->setCursorPosition(formatted.size());
    });
}

} // namespace ValidationUtils
