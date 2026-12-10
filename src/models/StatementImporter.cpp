#include "StatementImporter.h"

#include <algorithm>
#include <cmath>

#include <QFile>
#include <QMap>
#include <QRegularExpression>
#include <QSet>
#include <QTextStream>

namespace {

// Разбирает строку CSV с учётом кавычек ("...")
QStringList splitCsvLine(const QString& line, QChar delimiter) {
    QStringList fields;
    QString current;
    bool inQuotes = false;

    for (int i = 0; i < line.size(); ++i) {
        const QChar ch = line[i];
        if (ch == '"') {
            if (inQuotes && i + 1 < line.size() && line[i + 1] == '"') {
                current += '"';
                ++i;
            } else {
                inQuotes = !inQuotes;
            }
        } else if (ch == delimiter && !inQuotes) {
            fields << current.trimmed();
            current.clear();
        } else {
            current += ch;
        }
    }
    fields << current.trimmed();
    return fields;
}

QChar detectDelimiter(const QString& headerLine) {
    const int semi = headerLine.count(';');
    const int comma = headerLine.count(',');
    const int tab = headerLine.count('\t');

    if (semi >= comma && semi >= tab && semi > 0) return ';';
    if (tab >= comma && tab > 0) return '\t';
    return ',';
}

QDate parseFlexibleDate(QString text) {
    text = text.trimmed();
    // Отбрасываем время, если в ячейке формат "15.11.2026 14:32:00"
    const int spaceIdx = text.indexOf(' ');
    if (spaceIdx > 0) {
        text = text.left(spaceIdx);
    }

    const QStringList formats = {
        "dd.MM.yyyy", "yyyy-MM-dd", "dd/MM/yyyy", "dd-MM-yyyy", "dd.MM.yy"
    };
    for (const auto& fmt : formats) {
        QDate d = QDate::fromString(text, fmt);
        if (d.isValid()) {
            if (d.year() < 2000) {
                d = d.addYears(100);
            }
            return d;
        }
    }
    return {};
}

// Возвращает число со знаком (отрицательное для списания, положительное для зачисления)
bool parseAmount(QString text, double& outValue, QString& detectedCurrency) {
    text = text.trimmed().toUpper();
    if (text.contains("USD") || text.contains('$')) {
        detectedCurrency = "USD";
    } else if (text.contains("EUR") || text.contains(QChar(0x20AC))) {
        detectedCurrency = "EUR";
    } else if (text.contains("RUB") || text.contains(QChar(0x20BD))) {
        detectedCurrency = "RUB";
    } else if (text.contains("BYN")) {
        detectedCurrency = "BYN";
    }

    // Убираем пробелы, неразрывные пробелы и всё, кроме цифр, знака и разделителей
    text.remove(' ');
    text.remove(QChar(0x00A0));
    text.replace(',', '.');

    static const QRegularExpression re(R"([-+]?\d+(?:\.\d+)?)");
    const auto match = re.match(text);
    if (!match.hasMatch()) {
        return false;
    }

    bool ok = false;
    outValue = match.captured(0).toDouble(&ok);
    return ok;
}

// Нормализует название продавца для группировки ("Spotify *1234" -> "spotify")
QString normalizeMerchant(QString name) {
    name = name.toLower().trimmed();
    static const QRegularExpression noiseRe(R"([*#№/\\]+|\b\d{2,}\b)");
    name.remove(noiseRe);
    static const QRegularExpression spacesRe(R"(\s+)");
    name.replace(spacesRe, " ");
    return name.trimmed();
}

QString guessCategory(const QString& name) {
    const QString low = name.toLower();
    if (low.contains("spotify") || low.contains("netflix") || low.contains("youtube") ||
        low.contains("yandex") || low.contains("яндекс") || low.contains("кинопоиск") ||
        low.contains("apple music") || low.contains("ivi") || low.contains("okko")) {
        return "Стриминг и музыка";
    }
    if (low.contains("icloud") || low.contains("google") || low.contains("github") ||
        low.contains("chatgpt") || low.contains("openai") || low.contains("adobe") ||
        low.contains("microsoft") || low.contains("jetbrains") || low.contains("dropbox")) {
        return "Облако и софт";
    }
    if (low.contains("a1") || low.contains("а1") || low.contains("мтс") ||
        low.contains("mts") || low.contains("life") || low.contains("белтелеком") ||
        low.contains("интернет")) {
        return "Связь и интернет";
    }
    if (low.contains("steam") || low.contains("playstation") || low.contains("xbox") ||
        low.contains("epic") || low.contains("game")) {
        return "Игры";
    }
    if (low.contains("gym") || low.contains("фитнес") || low.contains("адреналин") ||
        low.contains("спорт") || low.contains("бассейн")) {
        return "Спорт и здоровье";
    }
    return "Другое";
}

QDate advanceToUpcomingDate(QDate lastDate, BillingCycle cycle, int customDays) {
    const QDate today = QDate::currentDate();
    QDate next = lastDate;

    auto stepOnce = [&](QDate d) {
        switch (cycle) {
            case BillingCycle::Weekly:     return d.addDays(7);
            case BillingCycle::Monthly:    return d.addMonths(1);
            case BillingCycle::Yearly:     return d.addYears(1);
            case BillingCycle::CustomDays: return d.addDays(qMax(1, customDays));
            default:                       return d.addMonths(1);
        }
    };

    next = stepOnce(next);
    int guard = 0;
    while (next < today && guard < 120) {
        next = stepOnce(next);
        ++guard;
    }
    return next;
}

} // namespace

QVector<BankTransaction> StatementImporter::parseCsvFile(const QString& filePath,
                                                         QString* errorOut)
{
    QVector<BankTransaction> result;

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        if (errorOut) {
            *errorOut = "Не удалось открыть файл: " + file.errorString();
        }
        return result;
    }

    QTextStream in(&file);
    QStringList lines;
    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        if (!line.isEmpty()) {
            lines << line;
        }
    }

    if (lines.size() < 2) {
        if (errorOut) {
            *errorOut = "Файл пуст или содержит меньше двух строк.";
        }
        return result;
    }

    const QChar delimiter = detectDelimiter(lines.first());
    const QStringList headers = splitCsvLine(lines.first(), delimiter);

    int dateCol = -1;
    int merchantCol = -1;
    int amountCol = -1;
    int currencyCol = -1;

    for (int i = 0; i < headers.size(); ++i) {
        const QString h = headers[i].toLower();
        if (dateCol < 0 && (h.contains("дата") || h.contains("date"))) {
            dateCol = i;
        } else if (merchantCol < 0 && (h.contains("описан") || h.contains("назнач") ||
                                       h.contains("получат") || h.contains("сервис") ||
                                       h.contains("назван") || h.contains("merchant") ||
                                       h.contains("desc") || h.contains("name"))) {
            merchantCol = i;
        } else if (amountCol < 0 && (h.contains("сумм") || h.contains("amount") ||
                                     h.contains("списан") || h.contains("итого"))) {
            amountCol = i;
        } else if (currencyCol < 0 && (h.contains("валют") || h.contains("curr"))) {
            currencyCol = i;
        }
    }

    // Если заголовки нестандартные, пробуем базовый порядок: Дата;Описание;Сумма;Валюта
    if (dateCol < 0 || merchantCol < 0 || amountCol < 0) {
        if (headers.size() >= 3) {
            dateCol = 0;
            merchantCol = 1;
            amountCol = 2;
            currencyCol = (headers.size() >= 4) ? 3 : -1;
        } else {
            if (errorOut) {
                *errorOut = "Не удалось распознать столбцы выписки (нужны Дата, Описание, Сумма).";
            }
            return result;
        }
    }

    struct RawRow {
        QDate date;
        QString merchant;
        double signedAmount = 0.0;
        QString currency;
    };

    QVector<RawRow> rawRows;
    bool hasNegative = false;

    for (int i = 1; i < lines.size(); ++i) {
        const QStringList cols = splitCsvLine(lines[i], delimiter);
        const int maxIdx = qMax(qMax(dateCol, merchantCol), amountCol);
        if (cols.size() <= maxIdx) {
            continue;
        }

        const QDate date = parseFlexibleDate(cols[dateCol]);
        const QString merchant = cols[merchantCol].trimmed();
        if (!date.isValid() || merchant.isEmpty()) {
            continue;
        }

        QString currency = "BYN";
        if (currencyCol >= 0 && currencyCol < cols.size() && !cols[currencyCol].isEmpty()) {
            currency = cols[currencyCol].trimmed().toUpper();
        }

        double signedAmount = 0.0;
        if (!parseAmount(cols[amountCol], signedAmount, currency) || signedAmount == 0.0) {
            continue;
        }

        if (signedAmount < 0.0) {
            hasNegative = true;
        }
        rawRows.push_back({date, merchant, signedAmount, currency});
    }

    // Если в выписке расходы идут со знаком «минус», пропускаем положительные зачисления (зарплату и т.д.)
    for (const auto& r : rawRows) {
        if (hasNegative && r.signedAmount > 0.0) {
            continue;
        }
        result.push_back({r.date, r.merchant, std::fabs(r.signedAmount), r.currency});
    }

    if (result.isEmpty() && errorOut) {
        *errorOut = "В файле не найдено корректных операций расхода.";
    }
    return result;
}

QVector<DetectedSubscription> StatementImporter::detectRecurring(
    const QVector<BankTransaction>& transactions,
    const QVector<Subscription>& existingSubscriptions)
{
    // Собираем нормализованные названия уже добавленных подписок
    QSet<QString> existingNames;
    for (const auto& sub : existingSubscriptions) {
        existingNames.insert(normalizeMerchant(sub.name));
    }

    // Группируем операции по нормализованному названию + валюте
    QMap<QString, QVector<BankTransaction>> groups;
    for (const auto& tx : transactions) {
        const QString norm = normalizeMerchant(tx.merchant);
        if (norm.size() < 2) {
            continue;
        }
        groups[norm + "|" + tx.currency].push_back(tx);
    }

    QVector<DetectedSubscription> detected;

    for (auto it = groups.begin(); it != groups.end(); ++it) {
        auto& list = it.value();
        if (list.size() < 2) {
            continue;
        }

        std::sort(list.begin(), list.end(),
                  [](const BankTransaction& a, const BankTransaction& b) {
                      return a.date < b.date;
                  });

        // 1. Проверяем стабильность суммы (отклонение от средней не более 15%)
        double sumAmount = 0.0;
        for (const auto& tx : list) {
            sumAmount += tx.amount;
        }
        const double avgAmount = sumAmount / list.size();

        bool stableAmount = true;
        for (const auto& tx : list) {
            if (std::fabs(tx.amount - avgAmount) > avgAmount * 0.15) {
                stableAmount = false;
                break;
            }
        }
        if (!stableAmount) {
            continue;
        }

        // 2. Вычисляем интервалы между соседними списаниями
        QVector<int> intervals;
        for (int i = 1; i < list.size(); ++i) {
            const int diff = static_cast<int>(list[i - 1].date.daysTo(list[i].date));
            if (diff > 0) {
                intervals.push_back(diff);
            }
        }
        if (intervals.isEmpty()) {
            continue;
        }

        int totalDays = 0;
        int minInterval = intervals.first();
        int maxInterval = intervals.first();
        for (int d : intervals) {
            totalDays += d;
            minInterval = qMin(minInterval, d);
            maxInterval = qMax(maxInterval, d);
        }
        const int avgInterval = qRound(static_cast<double>(totalDays) / intervals.size());

        // Отсеиваем хаотичные покупки (разброс интервалов не больше 10 дней или 25% от среднего)
        const int allowedSpread = qMax(10, qRound(avgInterval * 0.25));
        if (avgInterval < 5 || (maxInterval - minInterval) > allowedSpread) {
            continue;
        }

        // 3. Определяем периодичность
        BillingCycle cycle = BillingCycle::CustomDays;
        int customDays = avgInterval;
        if (avgInterval >= 6 && avgInterval <= 8) {
            cycle = BillingCycle::Weekly;
            customDays = 7;
        } else if (avgInterval >= 26 && avgInterval <= 35) {
            cycle = BillingCycle::Monthly;
            customDays = 30;
        } else if (avgInterval >= 350 && avgInterval <= 380) {
            cycle = BillingCycle::Yearly;
            customDays = 365;
        }

        const BankTransaction& latest = list.last();
        const QString normName = normalizeMerchant(latest.merchant);

        Subscription sub;
        sub.name = latest.merchant;
        sub.category = guessCategory(latest.merchant);
        sub.amount = latest.amount;
        sub.currency = latest.currency;
        sub.cycle = cycle;
        sub.customDays = customDays;
        sub.nextPaymentDate = advanceToUpcomingDate(latest.date, cycle, customDays);
        sub.active = true;
        sub.notes = QString("Найдено из выписки (%1 списан.)").arg(list.size());

        DetectedSubscription item;
        item.subscription = sub;
        item.occurrences = list.size();
        item.avgIntervalDays = avgInterval;
        item.lastChargeDate = latest.date;
        item.alreadyExists = existingNames.contains(normName);

        detected.push_back(item);
    }

    std::sort(detected.begin(), detected.end(),
              [](const DetectedSubscription& a, const DetectedSubscription& b) {
                  if (a.alreadyExists != b.alreadyExists) {
                      return !a.alreadyExists; // Новые — вверху списка
                  }
                  return a.occurrences > b.occurrences;
              });

    return detected;
}

bool StatementImporter::createSampleCsv(const QString& filePath, QString* errorOut) {
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        if (errorOut) {
            *errorOut = "Не удалось создать файл: " + file.errorString();
        }
        return false;
    }

    QTextStream out(&file);
    out.setGenerateByteOrderMark(true);

    const QDate today = QDate::currentDate();
    auto fmt = [](const QDate& d) { return d.toString("dd.MM.yyyy"); };

    out << "Дата;Описание;Сумма;Валюта\n";
    // Регулярные подписки (алгоритм должен их найти)
    for (int m = 3; m >= 1; --m) {
        out << fmt(today.addMonths(-m).addDays(-4)) << ";Яндекс Плюс;-11.99;BYN\n";
        out << fmt(today.addMonths(-m).addDays(-1)) << ";A1 Интернет;-42.50;BYN\n";
        out << fmt(today.addMonths(-m).addDays(2))  << ";iCloud+ 200GB;-2.99;USD\n";
    }
    // Поступления и разовые покупки с разными суммами (алгоритм должен их отфильтровать)
    out << fmt(today.addDays(-40)) << ";Зарплата;2450.00;BYN\n";
    out << fmt(today.addDays(-35)) << ";Евроопт;-24.80;BYN\n";
    out << fmt(today.addDays(-22)) << ";Евроопт;-98.40;BYN\n";
    out << fmt(today.addDays(-10)) << ";Евроопт;-15.10;BYN\n";
    out << fmt(today.addDays(-7))  << ";Кофейня;-8.50;BYN\n";

    return true;
}