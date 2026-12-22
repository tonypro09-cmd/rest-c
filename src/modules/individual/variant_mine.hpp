#pragma once
// ============================================================================
// ВАРИАНТ: Модуль расчета оптимального уровня страховых резервов
//          (Insurance Reserve Optimizer)
//
// Модуль по данным страховой компании за год рассчитывает оптимальный
// уровень страховых резервов: нетто-премию, убыточность, базовый резерв,
// резерв с поправкой на сокращение нетто-ставки, гарантийную надбавку
// (риск-маржу) и итоговый оптимальный резерв.
//
// Реализован по образцу variant_roi.hpp.
// ВАЖНО: имя namespace — TaskVariant, так работает task.hpp.
// ============================================================================

#include <string>
#include <cmath>
#include "../../json.hpp"

namespace TaskVariant {

    // ------------------------------------------------------------------------
    // Структура входных данных. Соответствует полям JSON-запроса.
    // ------------------------------------------------------------------------
    struct Input {
        double annual_premium;        // годовая страховая премия, руб.
        double expense_ratio;         // расходы на ведение дела, %
        double claims_amount;         // состоявшиеся выплаты за год, руб.
        double deviation_coefficient; // коэффициент отклонений выплат
        double contingency_ratio;     // гарантийная надбавка (риск-маржа), %
    };

    // ------------------------------------------------------------------------
    // Структура выходных данных. Соответствует полям JSON-ответа.
    // ------------------------------------------------------------------------
    struct Output {
        double net_premium;           // нетто-премия, руб.
        double loss_ratio_percentage; // убыточность страховой суммы, %
        double base_reserve;          // базовый резерв, руб.
        double adjusted_reserve;      // резерв с поправкой на сокращение, руб.
        double risk_margin;           // гарантийная надбавка, руб.
        double optimal_reserve;       // оптимальный уровень резервов, руб.
        double funding_gap;           // превышение резерва над выплатами, руб.
    };

    // ------------------------------------------------------------------------
    // Проверка входных данных.
    // Возвращает "" если всё ок, иначе — текст ошибки.
    // ------------------------------------------------------------------------
    inline std::string validate(const Input& in) {
        if (in.annual_premium < 10000.0)
            return "annual_premium must be >= 10000.0";
        if (in.expense_ratio < 1.0 || in.expense_ratio > 50.0)
            return "expense_ratio must be in [1.0, 50.0]";
        if (in.claims_amount < 0.0)
            return "claims_amount must be >= 0.0";
        if (in.claims_amount > in.annual_premium)
            return "claims_amount must not exceed annual_premium (loss ratio <= 100%)";
        if (in.deviation_coefficient < 1.0 || in.deviation_coefficient > 3.0)
            return "deviation_coefficient must be in [1.0, 3.0]";
        if (in.contingency_ratio < 0.0 || in.contingency_ratio > 10.0)
            return "contingency_ratio must be in [0.0, 10.0]";
        return "";
    }

    // ------------------------------------------------------------------------
    // Основные расчёты. Формулы модуля страховых резервов.
    // ------------------------------------------------------------------------
    inline Output calculate(const Input& in) {
        Output out{};

        // Нетто-премия: премия за вычетом расходов на ведение дела
        out.net_premium = in.annual_premium * (1.0 - in.expense_ratio / 100.0);

        // Убыточность: доля выплат в годовой премии, %
        out.loss_ratio_percentage = (in.claims_amount / in.annual_premium) * 100.0;

        // Базовый резерв: нетто-премия, скорректированная на коэффициент отклонений
        out.base_reserve = out.net_premium * in.deviation_coefficient;

        // Поправка на сокращение нетто-ставки (6%), по аналогии с методикой РСА
        out.adjusted_reserve = out.base_reserve * (1.0 - 0.06);

        // Гарантийная надбавка (риск-маржа) от годовой премии
        out.risk_margin = in.annual_premium * in.contingency_ratio / 100.0;

        // Оптимальный уровень резервов
        out.optimal_reserve = out.adjusted_reserve + out.risk_margin;

        // Превышение резерва над состоявшимися выплатами
        out.funding_gap = out.optimal_reserve - in.claims_amount;

        return out;
    }

    // ------------------------------------------------------------------------
    // Разбор JSON-тела запроса в Input.
    // Простой парсер подходит для плоских JSON.
    // ------------------------------------------------------------------------
    inline Input parse(const std::string& body) {
        Input in{};

        auto get_d = [&](const std::string& key) -> double {
            auto p = body.find("\"" + key + "\"");
            if (p == std::string::npos) return 0.0;
            p = body.find(':', p);
            if (p == std::string::npos) return 0.0;
            try { return std::stod(body.substr(p + 1)); }
            catch (...) { return 0.0; }
        };

        in.annual_premium        = get_d("annual_premium");
        in.expense_ratio         = get_d("expense_ratio");
        in.claims_amount         = get_d("claims_amount");
        in.deviation_coefficient = get_d("deviation_coefficient");
        in.contingency_ratio     = get_d("contingency_ratio");
        return in;
    }

    // ------------------------------------------------------------------------
    // Формирование JSON-ответа из Output.
    // ------------------------------------------------------------------------
    inline std::string to_json(const Output& out) {
        JObj o;
        o.num("net_premium", out.net_premium);
        o.num("loss_ratio_percentage", out.loss_ratio_percentage);
        o.num("base_reserve", out.base_reserve);
        o.num("adjusted_reserve", out.adjusted_reserve);
        o.num("risk_margin", out.risk_margin);
        o.num("optimal_reserve", out.optimal_reserve);
        o.num("funding_gap", out.funding_gap);
        return o.str();
    }

} // namespace TaskVariant
