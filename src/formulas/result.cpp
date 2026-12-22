/*
 * Yutovo Editor
 * Copyright (C) 2022-2026 Yutovo developers. All rights reserved.
 * This file is a part of the Yutovo project
 * SPDX-License-Identifier: GPL-3.0-only
 */

#include "result.h"
#include <chrono>
#include "multiply.h"
#include "vector.h"
#include "matrix.h"

#undef GetObject
#include "plus.h"
#include "minus.h"
#include "power.h"
#include "division.h"
#include "../solver.h"
#include "code_string.h"
#include "code_block.h"
#include "equation.h"
#include "subscript.h"
#include "brackets.h"
#include "comma.h"
#include <boost/uuid/uuid.hpp>
#include <boost/uuid/uuid_generators.hpp>
#include <boost/uuid/uuid_io.hpp>

namespace yutovo
{

using namespace yutovo_solver;

//ResultRow

ResultRow::ResultRow(Document* _document) : 
    CodeColumn(_document)
{
    guid = boost::uuids::to_string(boost::uuids::random_generator()());
}

ResultRow::ResultRow(Element* parent) :
    CodeColumn(parent)
{
    guid = boost::uuids::to_string(boost::uuids::random_generator()());
}

bool ResultRow::Remake(bool with_elements)
{
    if (hidden)
    {
        if (document->break_remake || !visible)
            return false;

        StringFormatPtr base = GetStringFormat();
        if (!base)
            return false;
        StringFormatPtr format = document->string_formats->GetFormat(base, document->config.scale);
        if (!label_translated)
        {
            std::u32string translated = window->Translate(id, U"Show result");
            if (!translated.empty())
                label = translated; //an empty answer is an async translation (the web) - keep the source text
            label_translated = true; //do not queue a new translation task on every remake
        }
        Size s = window->GetTextSize(label, format);
        int padding = std::max(2, (int)std::round(3 * document->config.scale));
        rect.SetSize(s.width + padding * 2, s.height);
        baseline = rect.height / 2;

        if (rect != last_rect)
        {
            last_rect = rect;
            return true;
        }
        return false;
    }

    bool changed = CodeColumn::Remake(with_elements);

    if (elements->Count() == 0)
    {
        PutWaitingSymbol();
        parent->Remake(true);
        changed = true;
    }
    return changed;
}

void ResultRow::Draw() const
{
    if (!hidden)
    {
        Element::Draw();
        return;
    }

    //the collapsed box: a thin formula_frame_color frame with the translated label
    if (!IsVisible())
        return;
    Rect r = GetAbsoluteRect();
    if (document->selection.IsSelected(id))
        window->DrawFillRect(r.left, r.top, r.width, r.height, document->config.bg_selection_color);
    StringFormatPtr base = GetStringFormat();
    if (!base)
        return;
    StringFormatPtr format = document->string_formats->GetFormat(base, document->config.scale);
    Size s = window->GetTextSize(label, format);
    Rect text_rect(r.left + (r.width - s.width) / 2, r.top + (r.height - s.height) / 2, s.width, s.height);
    window->DrawRect(r.left, r.top, r.width, r.height, document->config.formula_frame_color);
    window->DrawText(ToBasicString(label), format, text_rect, format->text_color, GetBackgroundColor(), true);
}

void ResultRow::UpdateRect(bool with_elements)
{
    if (hidden)
        return;
    Element::UpdateRect(with_elements);
}

void ResultRow::UpdateDrawRect()
{
    if (!hidden)
    {
        Element::UpdateDrawRect();
        return;
    }
    //the collapsed box draws only the label - the content rows are not drawn and must not inflate the update region
    draw_rect = GetAbsoluteRect();
}

bool ResultRow::GetFirstCaretState(CaretState& caret_state, Selection* select)
{
    if (hidden)
        return false;
    return Element::GetFirstCaretState(caret_state, select);
}

bool ResultRow::GetLastCaretState(CaretState& caret_state, Selection* select)
{
    if (hidden)
        return false;
    return Element::GetLastCaretState(caret_state, select);
}

bool ResultRow::HasCaretState()
{
    if (hidden)
        return false;
    return Element::HasCaretState();
}

bool ResultRow::HasLastCaretState()
{
    if (hidden)
        return false;
    return Element::HasLastCaretState();
}

bool ResultRow::GetNearestCaretState(const int x, const int y, CaretState& caret_state)
{
    //a click on the collapsed box must not move the caret - the click is handled by MouseLButtonHold
    if (hidden)
        return false;
    return Element::GetNearestCaretState(x, y, caret_state);
}

bool ResultRow::GetElementAtCoords(const int x, const int y, const int margin, ElementId& _id)
{
    if (hidden)
    {
        //hit-test the label box only - the children are not drawn and their rects are stale
        Rect r = GetAbsoluteRect();
        r.left -= margin;
        r.top -= margin;
        r.width += margin * 2;
        r.height += margin * 2;
        if (r.IsPointInside(x, y))
        {
            _id = id;
            return true;
        }
        return false;
    }
    return Element::GetElementAtCoords(x, y, margin, _id);
}

bool ResultRow::MouseLButtonHold(const int x, const int y, MouseHoldType& hold_type, ElementId& hold_id)
{
    //a click on the collapsed box reveals the content
    if (hidden && GetAbsoluteRect().IsPointInside(x, y))
    {
        hold_type = MouseHoldType::SHOW_HIDDEN_RESULT;
        hold_id = id;
        return true;
    }
    return Element::MouseLButtonHold(x, y, hold_type, hold_id);
}

std::string ResultRow::ToHtml() const
{
    if (hidden)
        return "<mtext>" + ToBasicString(label) + "</mtext>";
    return CodeColumn::ToHtml();
}

bool ResultRow::IsHidden() const
{
    return hidden;
}

void ResultRow::SetHidden(bool value)
{
    hidden = value;
}

void ResultRow::ToJson(rapidjson::Value& value, rapidjson::Document::AllocatorType& alloc)
{
    if (!document->saving)
    {
        CodeColumn::ToJson(value, alloc);
        return;
    }

    rapidjson::Value _id(ElementIdToString(id).c_str(), alloc);
    value.AddMember("id", _id, alloc);
    value.AddMember("type", (int)type, alloc);

    rapidjson::Value arr(rapidjson::kArrayType);
    value.AddMember("elements", arr, alloc);
    if (hidden)
        value.AddMember("hidden", true, alloc);
}

void ResultRow::PutWaitingSymbol()
{
    bool c = caret->IsInsideElement(id);
    elements->Clear();
    elements->Add(ElementPtr(new CodeString(this, "~")));
    if (c)
        caret->SetState(id);
    elements->Get(0)->SetEditable(false);
    solving = true;
    parent->parent->Remake(true);
    parent->parent->UpdateRect();
}

void ResultRow::Solve(const ParserString& expression)
{
}

void ResultRow::PutResult(Result& result)
{
    solving = false;
}

void ResultRow::PutError(const Error& error)
{
    elements->Add(ElementPtr(new ErrorResult(this, error)));
    ElementId err_id = last_expression.GetElement(error.pos, error.size);
    if (!err_id.empty())
    {
        auto el = document->GetElement(err_id);
        if (el)
        {
            document->RemoveErrorMarks(parent->parent->id);
            document->AddErrorMark(err_id, 0, el->elements->Count());
            document->Redraw(err_id, false);
        }
    }
}

void ResultRow::Reset()
{
    elements->Clear();
    last_expression.Reset();
}

void ResultRow::BeforeReplace()
{
    replacing = true;
}

void ResultRow::AfterReplace()
{
    replacing = false;
    if (FindParent(ElementType::EQUATION) != ElementId{})
        return;
    
    //move the child elements outside
    int pos = parent->elements->GetChildPos(id);
    for (int i = 0; i < elements->Count();)
    {
        auto el = elements->Get(i);
        el->SetEditable(true);
        parent->elements->Move(el, pos++);
    }
    parent->elements->Remove(id);
}

void ResultRow::BeforePaste()
{
    //move child elements outside and remove this element
    int c = parent->elements->Count();
    for (int i = 0, j = 0; i < elements->Count();)
        parent->elements->Move(elements->Get(0), c + j++);
    parent->elements->RemoveAt(c - 1, 1);
}

void ResultRow::BeforeDelete()
{
    CodeColumn::BeforeDelete();
    
    if (solving && !replacing)
    {
        auto code = document->FindParent(id, ElementType::CODE_BLOCK);
        if (!code)
            return;
        document->BreakSolving(solving_id, guid, dynamic_cast<CodeBlock*>(code.get())->code_id);
        solving = false;
    }
}

void ResultRow::LogicalIdChanged(const LogicalId& last_id)
{
    if (!solving_id.empty())
        document->UpdateSolveId(guid, logical_id);
}

void ResultRow::AddElement(ElementPtr element)
{
    GetCurRow()->AddElement(element);
}

void ResultRow::PutVectorArrow()
{
    ElementPtr cur_row = GetCurRow();
    if (cur_row->elements->Count() == 0)
        return;
    ElementPtr vector_el(new Vector(this));
    vector_el->UpdateLevel(cur_row->level);
    Element* row = vector_el->elements->Get(1).get();
    row->elements->Clear();
    row->elements->Move(*cur_row->elements, 0);
    cur_row->AddElement(vector_el);
}

void ResultRow::MoveCurRowElements(Element* row)
{
    row->elements->Clear();
    row->elements->Move(*GetCurRow()->elements, 0);
}

void ResultRow::PutUnit(const Value& value)
{
    if (value.unit.IsEmpty())
        return;
    
    const yutovo_calculator::Unit& unit = value.unit;

    ElementPtr numerator(new CodeRow<>(this));
    numerator->elements->Clear();
    ElementPtr denomerator;
    for (auto& u : unit.unit)
    {
        auto s = ToBasicString(u.first);
        if (u.second > 0)
        {
            if (numerator->elements->Count() > 0)
                numerator->AddElement(ElementPtr(new Multiply(this)));
            if (u.second == 1)
                numerator->AddElement(CodeStringPtr(new CodeString(this, s)));
            else
            {
                PowerPtr p(new Power(this));
                p->AddBase(CodeStringPtr(new CodeString(p.get(), s)));
                p->AddExponent(CodeStringPtr(new CodeString(p.get(), std::to_string(u.second))));
                numerator->AddElement(p);
            }
        }
        else
        {
            if (!denomerator)
            {
                denomerator.reset(new CodeRow<>(this));
                denomerator->elements->Clear();
            }
            if (denomerator->elements->Count() > 0)
                denomerator->AddElement(ElementPtr(new Multiply(this)));
            if (u.second == -1)
                denomerator->AddElement(CodeStringPtr(new CodeString(this, s)));
            else
            {
                PowerPtr p(new Power(this));
                p->AddBase(CodeStringPtr(new CodeString(p.get(), s)));
                p->AddExponent(CodeStringPtr(new CodeString(p.get(), std::to_string(-u.second))));
                denomerator->AddElement(p);
            }
        }
    }

    ElementPtr s;
    if (unit.system != U"" && unit.system != U"SI")
    {
        s.reset(new Subscript(this));
        s->elements->Get(0)->elements->Clear();
        s->elements->Get(2)->elements->Clear();
        s->elements->Get(2)->elements->Add(CodeStringPtr(new CodeString(s.get(), unit.system)));
        AddElement(s);
    }

    if (denomerator)
    {
        auto* d = new Division(this);
        if (numerator->elements->Count() == 0)
            numerator->AddElement(CodeStringPtr(new CodeString(this, U"1")));
        d->AddNumerator(numerator);
        d->AddDenomerator(denomerator);
        if (s)
            s->elements->Get(0)->AddElement(ElementPtr(d));
        else
            AddElement(ElementPtr(d));
    }
    else
    {
        for (int i = 0; i < numerator->elements->Count(); ++i)
        {
            if (s)
                s->elements->Get(0)->AddElement(numerator->elements->Get(i));
            else
                AddElement(numerator->elements->Get(i));
        }
    }

    elements->Get(0)->SetEditable(false);
}

void ResultRow::AddExponent(Element* parent, const std::string& exponent)
{
    if (exponent.empty() || exponent == "0")
        return;
    
    //make mantissa*10^exponent
    parent->AddElement(ElementPtr(new Multiply(this)));
    PowerPtr p(new Power(parent));
    parent->AddElement(p);
    p->AddBase(CodeStringPtr(new CodeString(p.get(), "10")));
    if (exponent[0] == '-')
    {
        p->AddExponent(ElementPtr(new Minus(p.get())));
        p->AddExponent(CodeStringPtr(new CodeString(p.get(), exponent.substr(1, exponent.size() - 1))));
    }
    else
        p->AddExponent(CodeStringPtr(new CodeString(p.get(), exponent)));
}

void ResultRow::AddExponent(const std::string& exponent)
{
    AddExponent(GetCurRow().get(), exponent);
}

void ResultRow::AddNumber(const std::string& number)
{
    if (!number.empty() && number[0] == '-')
    {
        AddElement(ElementPtr(new Minus(this)));
        AddElement(CodeStringPtr(new CodeString(this, number.substr(1, number.size() - 1))));
    }
    else
        AddElement(ElementPtr(new CodeString(this, number)));
}

void ResultRow::AddOpenSquareBracket()
{
    AddElement(ElementPtr(new OpenBracket(this, ElementType::OPEN_SQUARE_BRACKET)));
}

void ResultRow::AddCloseSquareBracket()
{
    AddElement(ElementPtr(new CloseBracket(this, ElementType::CLOSE_SQUARE_BRACKET)));
}

void ResultRow::AddComma()
{
    AddElement(ElementPtr(new Comma(this)));
}

void ResultRow::AddResult()
{
    next_result = true; //adding next elements will be proceed on the next row
}

bool ResultRow::AddJsonElements(const std::string& json_str)
{
    rapidjson::Document doc;
    doc.Parse<rapidjson::kParseIterativeFlag>(json_str.c_str());
    if (doc.HasParseError() || !doc.IsObject())
        return false;
    if (!doc.HasMember("elements") || !doc["elements"].IsArray())
        return false;

    elements->Clear();
    const rapidjson::Value& elements_json = doc["elements"];
    rapidjson::Value::ConstArray arr = elements_json.GetArray();
    for (rapidjson::SizeType i = 0; i < arr.Size(); ++i)
    {
        if (!arr[i].IsObject())
            return false;
        Element* el = CreateFromJson(this, document, arr[i].GetObject(), doc.GetAllocator());
        if (!el)
            return false;
        elements->Add(ElementPtr(el));
    }
    return true;
}

void ResultRow::AddSymbolicElements(const std::string& expr)
{
    AddSymbolicElements(this, expr);
}

void ResultRow::AddSymbolicElements(Element* parent, const std::string& expr, int depth)
{
    auto is_utf8_continuation = 
        [](unsigned char c)
        {
            return (c & 0xC0) == 0x80;
        };
    auto is_ident_start = 
        [&is_utf8_continuation](unsigned char c) -> bool
        {
            return c == '_' || (!is_utf8_continuation(c) && (std::isalpha(c) || c >= 0x80));
        };
    auto is_ident_continuation = 
        [&is_utf8_continuation](unsigned char c) -> bool
        {
            return c == '_' || (!is_utf8_continuation(c) && (std::isalnum(c) || c >= 0x80));
        };

    for (size_t i = 0; i < expr.size();)
    {
        unsigned char c = static_cast<unsigned char>(expr[i]);
        if (isspace(c))
        {
            ++i;
            continue;
        }
        if (depth < max_symbolic_depth && i + 4 <= expr.size() && expr.substr(i, 4) == "pow(")
        {
            size_t start = i + 4;
            int brackets = 1;
            size_t comma_pos = std::string::npos;
            size_t j = start;
            while (j < expr.size() && brackets > 0)
            {
                if (expr[j] == '(')
                    ++brackets;
                else if (expr[j] == ')')
                    --brackets;
                if (brackets == 1 && expr[j] == ',' && comma_pos == std::string::npos)
                    comma_pos = j;
                if (brackets > 0)
                    ++j;
            }
            if (comma_pos != std::string::npos && j > start)
            {
                PowerPtr power(new Power(parent));
                AddSymbolicElements(power->GetBaseRow(), expr.substr(start, comma_pos - start), depth + 1);
                AddSymbolicElements(power->GetExponentRow(), expr.substr(comma_pos + 1, j - comma_pos - 1), depth + 1);
                parent->AddElement(power);
                i = j + 1;
                continue;
            }
        }
        if (is_ident_start(c))
        {
            size_t j = i + 1;
            while (j < expr.size() && is_utf8_continuation(static_cast<unsigned char>(expr[j])))
                ++j;
            while (j < expr.size() && is_ident_continuation(static_cast<unsigned char>(expr[j])))
            {
                ++j;
                while (j < expr.size() && is_utf8_continuation(static_cast<unsigned char>(expr[j])))
                    ++j;
            }
            parent->AddElement(ElementPtr(new CodeString(parent, expr.substr(i, j - i))));
            i = j;
        }
        else if (std::isdigit(c) || c == '.')
        {
            size_t j = i + 1;
            while (j < expr.size() && (std::isdigit(static_cast<unsigned char>(expr[j])) || expr[j] == '.'))
                ++j;
            parent->AddElement(ElementPtr(new CodeString(parent, expr.substr(i, j - i))));
            i = j;
        }
        else
        {
            switch (c)
            {
            case '+':
                parent->AddElement(ElementPtr(new Plus(parent)));
                ++i;
                break;
            case '-':
                parent->AddElement(ElementPtr(new Minus(parent)));
                ++i;
                break;
            case '*':
                parent->AddElement(ElementPtr(new Multiply(parent)));
                ++i;
                break;
            case '/':
            {
                Element* target = parent;
                ResultRow* result_row = dynamic_cast<ResultRow*>(parent);
                if (result_row)
                    target = result_row->GetCurRow().get();
                if (target->elements->Count() > 0)
                {
                    ElementPtr numerator = target->elements->Get(target->elements->Count() - 1);
                    target->elements->RemoveAt(target->elements->Count() - 1, 1);

                    size_t j = i + 1;
                    while (j < expr.size() && isspace(static_cast<unsigned char>(expr[j])))
                        ++j;

                    if (j < expr.size())
                    {
                        size_t end = j;
                        unsigned char nc = static_cast<unsigned char>(expr[j]);
                        if (is_ident_start(nc))
                        {
                            end = j + 1;
                            while (end < expr.size() && is_utf8_continuation(static_cast<unsigned char>(expr[end])))
                                ++end;
                            while (end < expr.size() && is_ident_continuation(static_cast<unsigned char>(expr[end])))
                            {
                                ++end;
                                while (end < expr.size() && is_utf8_continuation(static_cast<unsigned char>(expr[end])))
                                    ++end;
                            }
                        }
                        else if (std::isdigit(nc) || nc == '.')
                        {
                            end = j + 1;
                            while (end < expr.size() && (std::isdigit(static_cast<unsigned char>(expr[end])) || expr[end] == '.'))
                                ++end;
                        }
                        else if (j + 4 <= expr.size() && expr.substr(j, 4) == "pow(")
                        {
                            size_t pow_start = j + 4;
                            int brackets = 1;
                            size_t k = pow_start;
                            while (k < expr.size() && brackets > 0)
                            {
                                if (expr[k] == '(')
                                    ++brackets;
                                else if (expr[k] == ')')
                                    --brackets;
                                if (brackets > 0)
                                    ++k;
                            }
                            end = k + 1;
                        }
                        else
                        {
                            end = j + 1;
                        }

                        Division* d = new Division(parent);
                        d->AddNumerator(numerator);
                        d->AddDenomerator(ElementPtr(new CodeString(d, expr.substr(j, end - j))));
                        parent->AddElement(ElementPtr(d));
                        i = end;
                        continue;
                    }
                    else
                    {
                        parent->AddElement(numerator);
                        parent->AddElement(ElementPtr(new CodeString(parent, "/")));
                        ++i;
                    }
                }
                else
                {
                    parent->AddElement(ElementPtr(new CodeString(parent, "/")));
                    ++i;
                }
                break;
            }
            case '(':
                parent->AddElement(ElementPtr(new OpenBracket(parent, ElementType::OPEN_ROUND_BRACKET)));
                ++i;
                break;
            case ')':
                parent->AddElement(ElementPtr(new CloseBracket(parent, ElementType::CLOSE_ROUND_BRACKET)));
                ++i;
                break;
            case ',':
                parent->AddElement(ElementPtr(new Comma(parent)));
                ++i;
                break;
            default:
                parent->AddElement(ElementPtr(new CodeString(parent, std::string(1, expr[i]))));
                ++i;
                break;
            }
        }
    }
}

void ResultRow::RemoveExtraBrackets(Element* parent)
{
    if (!parent || !parent->elements)
        return;
    auto& elems = *parent->elements;
    for (int i = 0; i < (int)elems.Count(); ++i)
    {
        if (elems.Get(i)->type == yutovo::ElementType::MULTIPLY && i > 0)
        {
            int close_idx = i - 1;
            if (elems.Get(close_idx)->type != yutovo::ElementType::CLOSE_ROUND_BRACKET)
                continue;
            int depth = 1;
            int open_idx = -1;
            for (int j = close_idx - 1; j >= 0; --j)
            {
                auto t = elems.Get(j)->type;
                if (t == yutovo::ElementType::CLOSE_ROUND_BRACKET)
                    ++depth;
                else if (t == yutovo::ElementType::OPEN_ROUND_BRACKET)
                {
                    --depth;
                    if (depth == 0)
                    {
                        open_idx = j;
                        break;
                    }
                }
            }
            if (open_idx < 0)
                continue;
            //brackets that directly follow a code string are function call fences
            if (open_idx > 0 && elems.Get(open_idx - 1)->type == yutovo::ElementType::CODE_STRING)
                continue;
            bool has_operator = false;
            for (int j = open_idx + 1; j < close_idx; ++j)
            {
                auto t = elems.Get(j)->type;
                if (t == yutovo::ElementType::PLUS || t == yutovo::ElementType::MINUS || t == yutovo::ElementType::MULTIPLY)
                {
                    has_operator = true;
                    break;
                }
            }
            if (!has_operator)
            {
                elems.RemoveAt(close_idx, 1);
                elems.RemoveAt(open_idx, 1);
                i -= 2;
            }
        }
    }
}

ElementPtr ResultRow::GetCurRow()
{
    if (elements->Count() == 0 || next_result)
    {
        next_result = false;
        AddEmptyElement();
    }
    return elements->Get(elements->Count() - 1);
}

int ResultRow::GetCodeId()
{
    auto code = document->FindParent(id, ElementType::CODE_BLOCK);
    return dynamic_cast<CodeBlock*>(code.get())->code_id;
}

//RealResult

RealResult::RealResult(Document* _document) :
    ResultRow(_document),
    config(_document->config.real_result)
{
    type = ElementType::REAL_RESULT;
}

RealResult::RealResult(Element* parent) :
    ResultRow(parent)
{
    type = ElementType::REAL_RESULT;

    if (parent)
        config = parent->document->config.real_result;
}

RealResult::RealResult(Element* parent, const Config::RealResultConfig& _config) :
    ResultRow(parent), 
    config(_config)
{
    type = ElementType::REAL_RESULT;
}

Element* RealResult::Clone()
{
    return new RealResult(*this);
}

Element* RealResult::Create(Element* _parent)
{
    return new RealResult(_parent);
}

void RealResult::ToJson(rapidjson::Value& value, rapidjson::Document::AllocatorType& alloc)
{
    ResultRow::ToJson(value, alloc);
    config.ToJson(value, alloc);
    value.AddMember("with_angle_measure", with_angle_measure, alloc);
}

Element* RealResult::FromJson(Element* parent, Document* document, const rapidjson::Value::ConstObject& value, rapidjson::Document::AllocatorType& alloc)
{
    Config::RealResultConfig config;
    config.FromJson(value, alloc);
    auto* p = new RealResult(parent, config);
    if (value.HasMember("with_angle_measure") && value["with_angle_measure"].IsBool())
        p->with_angle_measure = value["with_angle_measure"].GetBool();
    return p;
}

void RealResult::Solve(const ParserString& expression)
{
    if (last_expression == expression && last_expression.Text() != U"")
        return;
    last_expression = expression;

    PutWaitingSymbol();

    solving_id = logical_id;
    //a fresh guid for every dispatched solve so that responses of the superseded solves of this element are ignored
    guid = boost::uuids::to_string(boost::uuids::random_generator()());
    last_solve_time = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    document->Solve(logical_id, guid, GetCodeId(), config, !GetParent(1)->visible, last_expression.Text(), 
        (delay && last_error_code != yutovo_solver::ErrorCode::SOLVER_RESTARTED_ERROR) ? document->config.solve_delay : 0);
    delay = true;
}

void RealResult::PutResult(Result& result)
{
    ResultRow::PutResult(result);

    solving_id.clear();
    unit_error = false;

    ElementPtr el = document->FindParent(id, ElementType::EQUATION);
    Equation* eq = (Equation*)el.get();
    eq->dependencies = result.dependencies;
    if (result.values.size() == 1)
        cast_units = result.values[0].cast_units;
    else
        cast_units.clear();

    last_error_code = result.error.error_code;
    if (result.error.error_code == yutovo_solver::ErrorCode::SOLVER_RESTARTED_ERROR)
    {
        eq->last_expression.Reset();
        return;
    }

    if (result.error.parser_error_code == yutovo_calculator::ParserExceptionCode::CannotCastToUnit && !config.unit.IsEmpty())
    {
        //try to resolve without casting to a unit
        config.unit = yutovo_calculator::Unit{};
        eq->last_expression.Reset();
        unit_error = true;
        document->ReSolve(eq->id);
        return;
    }

    elements->Clear();
    if (result.error.error_code != yutovo_solver::ErrorCode::OK)
    {
        PutError(result.error); //put error message
    }
    else
    {
        document->RemoveErrorMarks(parent->parent->id, &eq->dependencies);

        if (result.values.empty())
            return;
        Value& value = result.values[0];
        std::string mantissa = value.value["mantissa"];
        if (mantissa.empty())
            mantissa = value.value["value"];
        std::string exponent = value.value["exponent"];

        AddNumber(mantissa);
        AddExponent(exponent);
        PutUnit(value);

        if (config.show_angle_measure && result.values.size() == 1)
        {
            std::string angle_measure = AngleMeasureToString(result.values[0].angle_measure);
            with_angle_measure = !angle_measure.empty();
            if (!angle_measure.empty())
                AddElement(ElementPtr(new CodeString(this, "(" + angle_measure + ")", GetStringFormat())));
        }
    }

    if (elements->Count() > 0)
        elements->Get(0)->SetEditable(false);
    Remake(true);
    parent->Remake(true);
}

bool RealResult::SetConfig(const int precision, const int exp, const AngleMeasure default_angle_measure, const AngleMeasure result_angle_measure)
{
    if (precision != -1 && config.precision != precision)
        config.precision = precision;
    if (exp != -1 && config.exp != exp)
        config.exp = exp;
    if (default_angle_measure != AngleMeasure::None && config.default_angle_measure != default_angle_measure)
        config.default_angle_measure = default_angle_measure;
    if (result_angle_measure != AngleMeasure::None && config.result_angle_measure != result_angle_measure)
        config.result_angle_measure = result_angle_measure;
    
    ParserString expr = last_expression;
    last_expression.Reset();
    Solve(expr);
    return true;
}

bool RealResult::SetConfig(const yutovo_calculator::Unit& unit)
{
    if (config.unit == unit)
        return false;
    
    config.unit = unit;
    ParserString expr = last_expression;
    last_expression.Reset();
    Solve(expr);
    return true;
}

//IntegerResult

IntegerResult::IntegerResult(Document* _document) :
    ResultRow(_document),
    config(_document->config.integer_result)
{
    type = ElementType::INTEGER_RESULT;
}

IntegerResult::IntegerResult(Element* parent) :
    ResultRow(parent)
{
    type = ElementType::INTEGER_RESULT;

    if (parent)
        config = parent->document->config.integer_result;
}

IntegerResult::IntegerResult(Element* parent, const Config::IntegerResultConfig& _config) :
    ResultRow(parent)
{
    type = ElementType::INTEGER_RESULT;
    config = _config;
}

Element* IntegerResult::Clone()
{
    return new IntegerResult(*this);
}

Element* IntegerResult::Create(Element* _parent)
{
    return new IntegerResult(_parent);
}

void IntegerResult::ToJson(rapidjson::Value& value, rapidjson::Document::AllocatorType& alloc)
{
    ResultRow::ToJson(value, alloc);
    config.ToJson(value, alloc);
    value.AddMember("with_notation", with_notation, alloc);
}

Element* IntegerResult::FromJson(Element* parent, Document* document, const rapidjson::Value::ConstObject& value, rapidjson::Document::AllocatorType& alloc)
{
    Config::IntegerResultConfig config;
    config.FromJson(value, alloc);
    auto* p = new IntegerResult(parent, config);
    if (value.HasMember("with_notation") && value["with_notation"].IsBool())
        p->with_notation = value["with_notation"].GetBool();
    return p;
}

void IntegerResult::Solve(const ParserString& expression)
{
    if (last_expression == expression && last_expression.Text() != U"")
        return;
    last_expression = expression;

    PutWaitingSymbol();

    solving_id = logical_id;
    //a fresh guid for every dispatched solve so that responses of the superseded solves of this element are ignored
    guid = boost::uuids::to_string(boost::uuids::random_generator()());
    last_solve_time = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    document->Solve(logical_id, guid, GetCodeId(), config, !GetParent(1)->visible, last_expression.Text(), 
        (delay && last_error_code != yutovo_solver::ErrorCode::SOLVER_RESTARTED_ERROR) ? document->config.solve_delay : 0);
    delay = true;
}

void IntegerResult::PutResult(Result& result)
{
    ResultRow::PutResult(result);

    solving_id.clear();

    ElementPtr el = document->FindParent(id, ElementType::EQUATION);
    Equation* eq = (Equation*)el.get();
    eq->dependencies = result.dependencies;

    last_error_code = result.error.error_code;
    if (result.error.error_code == yutovo_solver::ErrorCode::SOLVER_RESTARTED_ERROR)
    {
        eq->last_expression.Reset();
        return;
    }

    elements->Clear();
    if (result.error.error_code != yutovo_solver::ErrorCode::OK)
    {
        PutError(result.error); //put error message
    }
    else
    {
        if (result.values.empty())
            return;
        Value& value = result.values[0];
        std::string val = value.value["value"];
        elements->Clear();
        AddNumber(val);

        config.result_notation = value.notation;
        
        if (config.show_notation)
        {
            std::string notation = NotationToString(value.notation);
            with_notation = !notation.empty();
            if (!notation.empty())
                AddElement(ElementPtr(new CodeString(this, "(" + notation + ")", GetStringFormat())));
        }
    }

    if (elements->Count() > 0)
        elements->Get(0)->SetEditable(false);
    if (elements->Count() > 1)
        elements->Get(1)->SetEditable(false);
    Remake(true);
    parent->Remake(true);
}

bool IntegerResult::SetConfig(Notation default_notation, Notation result_notation)
{
    if (config.default_notation == default_notation && config.result_notation == result_notation)
        return false;
    config.default_notation = default_notation;
    config.result_notation = result_notation;
    ParserString expr = last_expression;
    last_expression.Reset();
    Solve(expr);
    return true;
}

//RationalResult

RationalResult::RationalResult(Document* _document) :
    ResultRow(_document),
    config(_document->config.rational_result)
{
    type = ElementType::RATIONAL_RESULT;
}

RationalResult::RationalResult(Element* parent) :
    ResultRow(parent)
{
    type = ElementType::RATIONAL_RESULT;

    if (parent)
        config = parent->document->config.rational_result;
}

RationalResult::RationalResult(Element* parent, const Config::RationalResultConfig& _config) :
    ResultRow(parent)
{
    type = ElementType::RATIONAL_RESULT;
    config = _config;
}

Element* RationalResult::Clone()
{
    return new RationalResult(*this);
}

Element* RationalResult::Create(Element* _parent)
{
    return new RationalResult(_parent);
}

void RationalResult::ToJson(rapidjson::Value& value, rapidjson::Document::AllocatorType& alloc)
{
    ResultRow::ToJson(value, alloc);
    config.ToJson(value, alloc);
}

Element* RationalResult::FromJson(Element* parent, Document* document, const rapidjson::Value::ConstObject& value, rapidjson::Document::AllocatorType& alloc)
{
    Config::RationalResultConfig config;
    config.FromJson(value, alloc);
    return new RationalResult(parent, config);
}

void RationalResult::Solve(const ParserString& expression)
{
    if (last_expression == expression && last_expression.Text() != U"")
        return;
    last_expression = expression;

    PutWaitingSymbol();

    solving_id = logical_id;
    //a fresh guid for every dispatched solve so that responses of the superseded solves of this element are ignored
    guid = boost::uuids::to_string(boost::uuids::random_generator()());
    last_solve_time = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    document->Solve(logical_id, guid, GetCodeId(), config, !GetParent(1)->visible, last_expression.Text(), 
        (delay && last_error_code != yutovo_solver::ErrorCode::SOLVER_RESTARTED_ERROR) ? document->config.solve_delay : 0);
    delay = true;
}

void RationalResult::PutResult(Result& result)
{
    ResultRow::PutResult(result);

    solving_id.clear();
    unit_error = false;

    ElementPtr el = document->FindParent(id, ElementType::EQUATION);
    Equation* eq = (Equation*)el.get();
    eq->dependencies = result.dependencies;
    if (result.values.size() == 1)
        cast_units = result.values[0].cast_units;
    else
        cast_units.clear();

    last_error_code = result.error.error_code;
    if (result.error.error_code == yutovo_solver::ErrorCode::SOLVER_RESTARTED_ERROR)
    {
        eq->last_expression.Reset();
        return;
    }

    if (result.error.parser_error_code == yutovo_calculator::ParserExceptionCode::CannotCastToUnit && !config.unit.IsEmpty())
    {
        //try to resolve without casting to a unit
        config.unit = yutovo_calculator::Unit{};
        eq->last_expression.Reset();
        unit_error = true;
        document->ReSolve(eq->id);
        return;
    }

    elements->Clear();
    if (result.error.error_code != yutovo_solver::ErrorCode::OK)
    {
        PutError(result.error); //put error message
    }
    else
    {
        document->RemoveErrorMarks(parent->parent->id, &eq->dependencies);
        if (result.values.empty())
            return;
        
        Value& value = result.values[0];
        std::string integer = value.value["integer"];
        std::string numerator = value.value["numerator"];
        std::string denomerator = value.value["denomerator"];

        elements->Clear();
        if (numerator[0] == '-')
        {
            AddElement(ElementPtr(new Minus(this)));
            numerator = numerator.substr(1, numerator.size() - 1);
        }

        if (!integer.empty())
        {
            AddElement(ElementPtr(new CodeString(this, integer)));
        }

        if (numerator != "0")
        {
            if (denomerator == "1")
            {
                AddElement(ElementPtr(new CodeString(this, numerator)));
            }
            else
            {
                Division* d = new Division(this);
                AddElement(ElementPtr(d));
                d->AddNumerator(ElementPtr(new CodeString(this, numerator)));
                d->AddDenomerator(ElementPtr(new CodeString(this, denomerator)));
            }
        }
        else if (integer.empty())
        {
            AddNumber(numerator);
        }

        PutUnit(result.values[0]);
    }

    if (elements->Count() > 0)
        elements->Get(0)->SetEditable(false);
    Remake(true);
    parent->Remake(true);
}

bool RationalResult::SetConfig(FractionForm fraction_form)
{
    if (config.fraction_form == fraction_form)
        return false;
    config.fraction_form = fraction_form;
    ParserString expr = last_expression;
    last_expression.Reset();
    Solve(expr);
    return true;
}

bool RationalResult::SetConfig(const yutovo_calculator::Unit& unit)
{
    if (config.unit == unit)
        return false;
    
    config.unit = unit;
    ParserString expr = last_expression;
    last_expression.Reset();
    Solve(expr);
    return true;
}

//ComplexResult

ComplexResult::ComplexResult(Document* _document) :
    ResultRow(_document),
    config(_document->config.complex_result)
{
    type = ElementType::COMPLEX_RESULT;
}

ComplexResult::ComplexResult(Element* parent) :
    ResultRow(parent)
{
    type = ElementType::COMPLEX_RESULT;

    if (parent)
        config = parent->document->config.complex_result;
}

ComplexResult::ComplexResult(Element* parent, const Config::ComplexResultConfig& _config) :
    ResultRow(parent)
{
    type = ElementType::COMPLEX_RESULT;
    config = _config;
}

Element* ComplexResult::Clone()
{
    return new ComplexResult(*this);
}

Element* ComplexResult::Create(Element* _parent)
{
    return new ComplexResult(_parent);
}

void ComplexResult::ToJson(rapidjson::Value& value, rapidjson::Document::AllocatorType& alloc)
{
    ResultRow::ToJson(value, alloc);
    config.ToJson(value, alloc);
    value.AddMember("with_angle_measure", with_angle_measure, alloc);
}

Element* ComplexResult::FromJson(Element* parent, Document* document, const rapidjson::Value::ConstObject& value, rapidjson::Document::AllocatorType& alloc)
{
    Config::ComplexResultConfig config;
    config.FromJson(value, alloc);
    auto* p = new ComplexResult(parent, config);
    if (value.HasMember("with_angle_measure") && value["with_angle_measure"].IsBool())
        p->with_angle_measure = value["with_angle_measure"].GetBool();
    return p;
}

void ComplexResult::Solve(const ParserString& expression)
{
    if (last_expression == expression && last_expression.Text() != U"")
        return;
    last_expression = expression;

    PutWaitingSymbol();

    solving_id = logical_id;
    //a fresh guid for every dispatched solve so that responses of the superseded solves of this element are ignored
    guid = boost::uuids::to_string(boost::uuids::random_generator()());
    last_solve_time = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    document->Solve(logical_id, guid, GetCodeId(), config, !GetParent(1)->visible, last_expression.Text(), 
        (delay && last_error_code != yutovo_solver::ErrorCode::SOLVER_RESTARTED_ERROR) ? document->config.solve_delay : 0);
    delay = true;
}

void ComplexResult::PutResult(Result& result)
{
    ResultRow::PutResult(result);

    solving_id.clear();

    ElementPtr el = document->FindParent(id, ElementType::EQUATION);
    Equation* eq = (Equation*)el.get();
    eq->dependencies = result.dependencies;

    last_error_code = result.error.error_code;
    if (result.error.error_code == yutovo_solver::ErrorCode::SOLVER_RESTARTED_ERROR)
    {
        eq->last_expression.Reset();
        return;
    }

    elements->Clear();
    if (result.error.error_code != yutovo_solver::ErrorCode::OK)
    {
        PutError(result.error); //put error message
    }
    else
    {
        document->RemoveErrorMarks(parent->parent->id, &eq->dependencies);

        if (config.form == ComplexForm::Exponential || config.form == ComplexForm::Trigonometric)
        {
            for (Value& value : result.values)
            {
                std::string mantissa = value.value["module_mantissa"];
                std::string exponent = value.value["module_exponent"];

                if (!mantissa.empty())
                    AddNumber(mantissa);
                AddExponent(exponent);

                mantissa = value.value["argument_mantissa"];
                exponent = value.value["argument_exponent"];

                if (config.form == ComplexForm::Exponential)
                {
                    PowerPtr p(new Power(this));
                    p->AddBase(CodeStringPtr(new CodeString(p.get(), "e")));

                    if (!mantissa.empty())
                        p->AddExponent(ElementPtr(new CodeString(this, mantissa)));

                    AddExponent(p->elements->Get(2)->elements->Get(0).get(), exponent);

                    p->AddExponent(ElementPtr(new CodeString(this, document->config.language == yutovo_calculator::Language::Russian ? "j" : "i")));

                    AddElement(p);
                }
                else
                {
                    AddElement(ElementPtr(new OpenBracket(this, ElementType::OPEN_ROUND_BRACKET)));

                    AddElement(ElementPtr(new CodeString(this, "cos")));
                    AddElement(ElementPtr(new OpenBracket(this, ElementType::OPEN_ROUND_BRACKET)));
                    AddNumber(mantissa);
                    AddExponent(exponent);
                    AddElement(ElementPtr(new CloseBracket(this, ElementType::CLOSE_ROUND_BRACKET)));

                    AddElement(ElementPtr(new Plus(this)));

                    AddElement(ElementPtr(new CodeString(this, document->config.language == yutovo_calculator::Language::Russian ? "j" : "i")));

                    AddElement(ElementPtr(new Multiply(this)));

                    AddElement(ElementPtr(new CodeString(this, "sin")));
                    AddElement(ElementPtr(new OpenBracket(this, ElementType::OPEN_ROUND_BRACKET)));
                    AddNumber(mantissa);
                    AddExponent(exponent);
                    AddElement(ElementPtr(new CloseBracket(this, ElementType::CLOSE_ROUND_BRACKET)));

                    AddElement(ElementPtr(new CloseBracket(this, ElementType::CLOSE_ROUND_BRACKET)));
                }

                AddResult();
            }
        }
        else
        {
            for (Value& value : result.values)
            {
                std::string re_mantissa = value.value["re_mantissa"];
                std::string re_exponent = value.value["re_exponent"];

                if (!re_mantissa.empty())
                    AddNumber(re_mantissa);
                AddExponent(re_exponent);

                std::string im_mantissa = value.value["im_mantissa"];
                std::string im_exponent = value.value["im_exponent"];

                if (!im_mantissa.empty())
                {
                    if (im_mantissa[0] == '-')
                    {
                        AddElement(ElementPtr(new Minus(this)));
                        im_mantissa = im_mantissa.substr(1, im_mantissa.size() - 1);
                    }
                    else if (!re_mantissa.empty())
                        AddElement(ElementPtr(new Plus(this)));
                    AddNumber(im_mantissa);
                }
                if (!im_exponent.empty())
                    AddExponent(im_exponent);

                if (!im_mantissa.empty() || !im_exponent.empty())
                    AddElement(ElementPtr(new CodeString(this, document->config.language == yutovo_calculator::Language::Russian ? "j" : "i")));

                if (config.show_angle_measure)
                {
                    std::string angle_measure = AngleMeasureToString(value.angle_measure);
                    with_angle_measure = !angle_measure.empty();
                    if (!angle_measure.empty())
                        AddElement(ElementPtr(new CodeString(this, "(" + angle_measure + ")", GetStringFormat())));
                }

                AddResult();
            }
        }
    }

    for (int i = 0; i < elements->Count(); ++i)
        elements->Get(i)->SetEditable(false);
    Remake(true);
    parent->Remake(true);
}

bool ComplexResult::SetConfig(const int precision, const int exp, const AngleMeasure default_angle_measure, const AngleMeasure result_angle_measure)
{
    if (precision != -1 && config.precision != precision)
        config.precision = precision;
    if (exp != -1 && config.exp != exp)
        config.exp = exp;
    if (default_angle_measure != AngleMeasure::None && config.default_angle_measure != default_angle_measure)
        config.default_angle_measure = default_angle_measure;
    if (result_angle_measure != AngleMeasure::None && config.result_angle_measure != result_angle_measure)
        config.result_angle_measure = result_angle_measure;
    
    ParserString expr = last_expression;
    last_expression.Reset();
    Solve(expr);
    return true;
}

bool ComplexResult::SetConfig(const int precision, const int exp, const AngleMeasure default_angle_measure, const AngleMeasure result_angle_measure, 
    ComplexForm form, uint max_count)
{
    if (precision != -1 && config.precision != precision)
        config.precision = precision;
    if (exp != -1 && config.exp != exp)
        config.exp = exp;
    if (default_angle_measure != AngleMeasure::None && config.default_angle_measure != default_angle_measure)
        config.default_angle_measure = default_angle_measure;
    if (result_angle_measure != AngleMeasure::None && config.result_angle_measure != result_angle_measure)
        config.result_angle_measure = result_angle_measure;
    config.form = form;
    config.max_count = max_count;
    
    ParserString expr = last_expression;
    last_expression.Reset();
    Solve(expr);
    return true;
}

bool ComplexResult::SetConfig(ComplexForm form)
{
    config.form = form;
    ParserString expr = last_expression;
    last_expression.Reset();
    Solve(expr);
    return true;
}

//ArrayRealResult

ArrayRealResult::ArrayRealResult(Document* _document) :
    ResultRow(_document),
    config(_document->config.array_real_result)
{
    type = ElementType::ARRAY_REAL_RESULT;
}

ArrayRealResult::ArrayRealResult(Element* parent) :
    ResultRow(parent)
{
    type = ElementType::ARRAY_REAL_RESULT;

    if (parent)
        config = parent->document->config.array_real_result;
}

ArrayRealResult::ArrayRealResult(Element* parent, const Config::ArrayRealResultConfig& _config) :
    ResultRow(parent), 
    config(_config)
{
    type = ElementType::ARRAY_REAL_RESULT;
}

Element* ArrayRealResult::Clone()
{
    return new ArrayRealResult(*this);
}

Element* ArrayRealResult::Create(Element* _parent)
{
    return new ArrayRealResult(_parent);
}

void ArrayRealResult::ToJson(rapidjson::Value& value, rapidjson::Document::AllocatorType& alloc)
{
    ResultRow::ToJson(value, alloc);
    config.ToJson(value, alloc);
    value.AddMember("with_angle_measure", with_angle_measure, alloc);
}

Element* ArrayRealResult::FromJson(Element* parent, Document* document, const rapidjson::Value::ConstObject& value, rapidjson::Document::AllocatorType& alloc)
{
    Config::ArrayRealResultConfig config;
    config.FromJson(value, alloc);
    auto* p = new ArrayRealResult(parent, config);
    if (value.HasMember("with_angle_measure") && value["with_angle_measure"].IsBool())
        p->with_angle_measure = value["with_angle_measure"].GetBool();
    return p;
}

void ArrayRealResult::Solve(const ParserString& expression)
{
    if (last_expression == expression && last_expression.Text() != U"")
        return;
    last_expression = expression;

    PutWaitingSymbol();

    solving_id = logical_id;
    //a fresh guid for every dispatched solve so that responses of the superseded solves of this element are ignored
    guid = boost::uuids::to_string(boost::uuids::random_generator()());
    last_solve_time = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    document->Solve(logical_id, guid, GetCodeId(), config, !GetParent(1)->visible, last_expression.Text(), 
        (delay && last_error_code != yutovo_solver::ErrorCode::SOLVER_RESTARTED_ERROR) ? document->config.solve_delay : 0);
    delay = true;
}

void ArrayRealResult::PutResult(Result& result)
{
    ResultRow::PutResult(result);

    solving_id.clear();

    ElementPtr el = document->FindParent(id, ElementType::EQUATION);
    Equation* eq = (Equation*)el.get();
    eq->dependencies = result.dependencies;

    last_error_code = result.error.error_code;
    if (result.error.error_code == yutovo_solver::ErrorCode::SOLVER_RESTARTED_ERROR)
    {
        eq->last_expression.Reset();
        return;
    }

    elements->Clear();
    if (result.error.error_code != yutovo_solver::ErrorCode::OK)
    {
        PutError(result.error); //put error message
    }
    else
    {
        document->RemoveErrorMarks(parent->parent->id, &eq->dependencies);

        if (result.values.empty())
        {
            AddOpenSquareBracket();
            AddCloseSquareBracket();
        }
        else
        {
            auto add_value = 
                [this](Value& value)
                {
                    std::string mantissa = value.value["mantissa"];
                    std::string exponent = value.value["exponent"];
                    AddNumber(mantissa);
                    AddExponent(exponent);
                    PutUnit(value);
                };

            if (result.values.size() == 1)
            {
                add_value(result.values[0]); //without square brackets
            }
            else
            {
                AddOpenSquareBracket();
                for (size_t i = 0; i < result.values.size(); ++i)
                {
                    add_value(result.values[i]);
                    if (i < result.values.size() - 1)
                        AddComma();
                }
                AddCloseSquareBracket();
            }
        }
    }

    if (elements->Count() > 0)
        elements->Get(0)->SetEditable(false);
    Remake(true);
    parent->Remake(true);
}

bool ArrayRealResult::SetConfig(const int precision, const int exp, const AngleMeasure default_angle_measure, const AngleMeasure result_angle_measure)
{
    if (precision != -1 && config.precision != precision)
        config.precision = precision;
    if (exp != -1 && config.exp != exp)
        config.exp = exp;
    if (default_angle_measure != AngleMeasure::None && config.default_angle_measure != default_angle_measure)
        config.default_angle_measure = default_angle_measure;
    if (result_angle_measure != AngleMeasure::None && config.result_angle_measure != result_angle_measure)
        config.result_angle_measure = result_angle_measure;
    
    ParserString expr = last_expression;
    last_expression.Reset();
    Solve(expr);
    return true;
}

bool ArrayRealResult::SetConfig(const yutovo_calculator::Unit& unit)
{
    if (config.unit == unit)
        return false;
    
    config.unit = unit;
    ParserString expr = last_expression;
    last_expression.Reset();
    Solve(expr);
    return true;
}

//SymbolicRealResult

SymbolicRealResult::SymbolicRealResult(Document* _document) :
    RealResult(_document)
{
    type = ElementType::SYMBOLIC_REAL_RESULT;
}

SymbolicRealResult::SymbolicRealResult(Element* parent) :
    RealResult(parent)
{
    type = ElementType::SYMBOLIC_REAL_RESULT;
}

SymbolicRealResult::SymbolicRealResult(Element* parent, const Config::RealResultConfig& _config) :
    RealResult(parent, _config)
{
    type = ElementType::SYMBOLIC_REAL_RESULT;
}

Element* SymbolicRealResult::Clone()
{
    return new SymbolicRealResult(*this);
}

Element* SymbolicRealResult::Create(Element* _parent)
{
    return new SymbolicRealResult(_parent);
}

void SymbolicRealResult::ToJson(rapidjson::Value& value, rapidjson::Document::AllocatorType& alloc)
{
    RealResult::ToJson(value, alloc);
}

Element* SymbolicRealResult::FromJson(Element* parent, Document* document, const rapidjson::Value::ConstObject& value, rapidjson::Document::AllocatorType& alloc)
{
    Config::RealResultConfig config;
    config.FromJson(value, alloc);
    auto* p = new SymbolicRealResult(parent, config);
    if (value.HasMember("with_angle_measure") && value["with_angle_measure"].IsBool())
        p->with_angle_measure = value["with_angle_measure"].GetBool();
    return p;
}

void SymbolicRealResult::Solve(const ParserString& expression)
{
    if (last_expression == expression && last_expression.Text() != U"")
        return;
    last_expression = expression;

    PutWaitingSymbol();

    solving_id = logical_id;
    //a fresh guid for every dispatched solve so that responses of the superseded solves of this element are ignored
    guid = boost::uuids::to_string(boost::uuids::random_generator()());
    last_solve_time = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    document->SolveSymbolicReal(logical_id, guid, GetCodeId(), config, !GetParent(1)->visible, last_expression.Text(),
        (delay && last_error_code != yutovo_solver::ErrorCode::SOLVER_RESTARTED_ERROR) ? document->config.solve_delay : 0);
    delay = true;
}

//SymbolicRationalResult

SymbolicRationalResult::SymbolicRationalResult(Document* _document) :
    RationalResult(_document)
{
    type = ElementType::SYMBOLIC_RATIONAL_RESULT;
}

SymbolicRationalResult::SymbolicRationalResult(Element* parent) :
    RationalResult(parent)
{
    type = ElementType::SYMBOLIC_RATIONAL_RESULT;
}

SymbolicRationalResult::SymbolicRationalResult(Element* parent, const Config::RationalResultConfig& _config) :
    RationalResult(parent, _config)
{
    type = ElementType::SYMBOLIC_RATIONAL_RESULT;
}

Element* SymbolicRationalResult::Clone()
{
    return new SymbolicRationalResult(*this);
}

Element* SymbolicRationalResult::Create(Element* _parent)
{
    return new SymbolicRationalResult(_parent);
}

void SymbolicRationalResult::ToJson(rapidjson::Value& value, rapidjson::Document::AllocatorType& alloc)
{
    RationalResult::ToJson(value, alloc);
}

Element* SymbolicRationalResult::FromJson(Element* parent, Document* document, const rapidjson::Value::ConstObject& value, rapidjson::Document::AllocatorType& alloc)
{
    Config::RationalResultConfig config;
    config.FromJson(value, alloc);
    return new SymbolicRationalResult(parent, config);
}

void SymbolicRationalResult::Solve(const ParserString& expression)
{
    if (last_expression == expression && last_expression.Text() != U"")
        return;
    last_expression = expression;

    PutWaitingSymbol();

    solving_id = logical_id;
    //a fresh guid for every dispatched solve so that responses of the superseded solves of this element are ignored
    guid = boost::uuids::to_string(boost::uuids::random_generator()());
    last_solve_time = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    document->SolveSymbolicRational(logical_id, guid, GetCodeId(), config, !GetParent(1)->visible, last_expression.Text(),
        (delay && last_error_code != yutovo_solver::ErrorCode::SOLVER_RESTARTED_ERROR) ? document->config.solve_delay : 0);
    delay = true;
}

//SymbolicComplexResult

SymbolicComplexResult::SymbolicComplexResult(Document* _document) :
    ComplexResult(_document)
{
    type = ElementType::SYMBOLIC_COMPLEX_RESULT;
}

SymbolicComplexResult::SymbolicComplexResult(Element* parent) :
    ComplexResult(parent)
{
    type = ElementType::SYMBOLIC_COMPLEX_RESULT;
}

SymbolicComplexResult::SymbolicComplexResult(Element* parent, const Config::ComplexResultConfig& _config) :
    ComplexResult(parent, _config)
{
    type = ElementType::SYMBOLIC_COMPLEX_RESULT;
}

Element* SymbolicComplexResult::Clone()
{
    return new SymbolicComplexResult(*this);
}

Element* SymbolicComplexResult::Create(Element* _parent)
{
    return new SymbolicComplexResult(_parent);
}

void SymbolicComplexResult::ToJson(rapidjson::Value& value, rapidjson::Document::AllocatorType& alloc)
{
    ComplexResult::ToJson(value, alloc);
}

Element* SymbolicComplexResult::FromJson(Element* parent, Document* document, const rapidjson::Value::ConstObject& value, rapidjson::Document::AllocatorType& alloc)
{
    Config::ComplexResultConfig config;
    config.FromJson(value, alloc);
    auto* p = new SymbolicComplexResult(parent, config);
    if (value.HasMember("with_angle_measure") && value["with_angle_measure"].IsBool())
        p->with_angle_measure = value["with_angle_measure"].GetBool();
    return p;
}

void SymbolicComplexResult::Solve(const ParserString& expression)
{
    if (last_expression == expression && last_expression.Text() != U"")
        return;
    last_expression = expression;

    PutWaitingSymbol();

    solving_id = logical_id;
    //a fresh guid for every dispatched solve so that responses of the superseded solves of this element are ignored
    guid = boost::uuids::to_string(boost::uuids::random_generator()());
    last_solve_time = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    document->SolveSymbolicComplex(logical_id, guid, GetCodeId(), config, !GetParent(1)->visible, last_expression.Text(),
        (delay && last_error_code != yutovo_solver::ErrorCode::SOLVER_RESTARTED_ERROR) ? document->config.solve_delay : 0);
    delay = true;
}

void SymbolicComplexResult::PutResult(Result& result)
{
    if (result.error.error_code == yutovo_solver::ErrorCode::OK && !result.values.empty())
    {
        std::string json = result.values[0].value["json"];
        if (!json.empty() && AddJsonElements(json))
        {
            ResultRow::PutResult(result);
            solving_id.clear();
            ElementPtr el = document->FindParent(id, ElementType::EQUATION);
            Equation* eq = (Equation*)el.get();
            eq->dependencies = result.dependencies;
            last_error_code = result.error.error_code;
            if (last_error_code == yutovo_solver::ErrorCode::SOLVER_RESTARTED_ERROR)
            {
                eq->last_expression.Reset();
                return;
            }
            document->RemoveErrorMarks(parent->parent->id, &eq->dependencies);
            if (elements->Count() > 0)
                RemoveExtraBrackets(elements->Get(elements->Count() - 1).get());
            if (elements->Count() > 0)
                elements->Get(0)->SetEditable(false);
            Remake(true);
            parent->Remake(true);
            return;
        }

        std::string value = result.values[0].value["value"];
        if (!value.empty())
        {
            ResultRow::PutResult(result);
            solving_id.clear();
            ElementPtr el = document->FindParent(id, ElementType::EQUATION);
            Equation* eq = (Equation*)el.get();
            eq->dependencies = result.dependencies;
            last_error_code = result.error.error_code;
            if (result.error.error_code == yutovo_solver::ErrorCode::SOLVER_RESTARTED_ERROR)
            {
                eq->last_expression.Reset();
                return;
            }
            elements->Clear();
            document->RemoveErrorMarks(parent->parent->id, &eq->dependencies);
            AddSymbolicElements(value);
            if (elements->Count() > 0)
                RemoveExtraBrackets(elements->Get(elements->Count() - 1).get());
            if (elements->Count() > 0)
                elements->Get(0)->SetEditable(false);
            Remake(true);
            parent->Remake(true);
            return;
        }
    }
    ComplexResult::PutResult(result);
}

static bool IsNumericString(const std::string& s)
{
    for (char c : s)
        if (!isdigit(static_cast<unsigned char>(c)) && c != '.')
            return false;
    return !s.empty();
}

void SymbolicRationalResult::PutResult(Result& result)
{
    if (result.error.error_code == yutovo_solver::ErrorCode::OK && !result.values.empty())
    {
        std::string json = result.values[0].value["json"];
        if (!json.empty() && AddJsonElements(json))
        {
            ResultRow::PutResult(result);
            solving_id.clear();
            unit_error = false;
            ElementPtr el = document->FindParent(id, ElementType::EQUATION);
            Equation* eq = (Equation*)el.get();
            eq->dependencies = result.dependencies;
            last_error_code = result.error.error_code;
            if (last_error_code == yutovo_solver::ErrorCode::SOLVER_RESTARTED_ERROR)
            {
                eq->last_expression.Reset();
                return;
            }
            document->RemoveErrorMarks(parent->parent->id, &eq->dependencies);
            if (elements->Count() > 0)
                RemoveExtraBrackets(elements->Get(elements->Count() - 1).get());
            if (elements->Count() > 0)
                elements->Get(0)->SetEditable(false);
            Remake(true);
            parent->Remake(true);
            return;
        }

        std::string value = result.values[0].value["value"];
        if (!value.empty())
        {
            ResultRow::PutResult(result);
            solving_id.clear();
            unit_error = false;
            ElementPtr el = document->FindParent(id, ElementType::EQUATION);
            Equation* eq = (Equation*)el.get();
            eq->dependencies = result.dependencies;
            last_error_code = result.error.error_code;
            if (result.error.error_code == yutovo_solver::ErrorCode::SOLVER_RESTARTED_ERROR)
            {
                eq->last_expression.Reset();
                return;
            }
            elements->Clear();
            document->RemoveErrorMarks(parent->parent->id, &eq->dependencies);
            AddSymbolicElements(value);

            if (elements->Count() > 0)
            {
                auto& row_elements = *elements->Get(elements->Count() - 1)->elements;
                for (size_t i = 0; i + 2 < row_elements.Count();)
                {
                    auto el1 = row_elements.Get(i);
                    auto el2 = row_elements.Get(i + 1);
                    auto el3 = row_elements.Get(i + 2);
                    if (el1->type == ElementType::CODE_STRING &&
                        el2->type == ElementType::CODE_STRING &&
                        el3->type == ElementType::CODE_STRING)
                    {
                        std::string s1 = ToBasicString(dynamic_cast<CodeString*>(el1.get())->ToText());
                        std::string s2 = ToBasicString(dynamic_cast<CodeString*>(el2.get())->ToText());
                        std::string s3 = ToBasicString(dynamic_cast<CodeString*>(el3.get())->ToText());
                        if (s2 == "/" && IsNumericString(s1) && IsNumericString(s3))
                        {
                            Division* d = new Division(this);
                            d->AddNumerator(ElementPtr(new CodeString(d, s1)));
                            d->AddDenomerator(ElementPtr(new CodeString(d, s3)));
                            row_elements.Remove(el1);
                            row_elements.Remove(el2);
                            row_elements.Remove(el3);
                            row_elements.Insert(ElementPtr(d), i);
                            continue;
                        }
                    }
                    ++i;
                }
            }

            if (elements->Count() > 0)
                RemoveExtraBrackets(elements->Get(elements->Count() - 1).get());
            if (elements->Count() > 0)
                elements->Get(0)->SetEditable(false);
            Remake(true);
            parent->Remake(true);
            return;
        }
    }
    RationalResult::PutResult(result);
}

void SymbolicRealResult::PutResult(Result& result)
{
    if (result.error.error_code == yutovo_solver::ErrorCode::OK && !result.values.empty())
    {
        std::string json = result.values[0].value["json"];
        if (!json.empty() && AddJsonElements(json))
        {
            ResultRow::PutResult(result);
            solving_id.clear();
            unit_error = false;
            ElementPtr el = document->FindParent(id, ElementType::EQUATION);
            Equation* eq = (Equation*)el.get();
            eq->dependencies = result.dependencies;
            last_error_code = result.error.error_code;
            if (last_error_code == yutovo_solver::ErrorCode::SOLVER_RESTARTED_ERROR)
            {
                eq->last_expression.Reset();
                return;
            }
            document->RemoveErrorMarks(parent->parent->id, &eq->dependencies);
            if (elements->Count() > 0)
                RemoveExtraBrackets(elements->Get(elements->Count() - 1).get());
            if (elements->Count() > 0)
                elements->Get(0)->SetEditable(false);
            Remake(true);
            parent->Remake(true);
            return;
        }

        std::string value = result.values[0].value["value"];
        bool is_symbolic = false;
        for (unsigned char c : value)
        {
            if (c >= 0x80 || std::isalpha(c))
            {
                is_symbolic = true;
                break;
            }
        }
        if (is_symbolic)
        {
            ResultRow::PutResult(result);
            solving_id.clear();
            unit_error = false;
            ElementPtr el = document->FindParent(id, ElementType::EQUATION);
            Equation* eq = (Equation*)el.get();
            eq->dependencies = result.dependencies;
            last_error_code = result.error.error_code;
            if (result.error.error_code == yutovo_solver::ErrorCode::SOLVER_RESTARTED_ERROR)
            {
                eq->last_expression.Reset();
                return;
            }
            elements->Clear();
            document->RemoveErrorMarks(parent->parent->id, &eq->dependencies);
            AddSymbolicElements(value);
            if (elements->Count() > 0)
                RemoveExtraBrackets(elements->Get(elements->Count() - 1).get());
            if (elements->Count() > 0)
                elements->Get(0)->SetEditable(false);
            Remake(true);
            parent->Remake(true);
            return;
        }
    }
    RealResult::PutResult(result);
}

//VectorRealResult

VectorRealResult::VectorRealResult(Document* _document) :
    RealResult(_document)
{
    type = ElementType::VECTOR_REAL_RESULT;
}

VectorRealResult::VectorRealResult(Element* parent) :
    RealResult(parent)
{
    type = ElementType::VECTOR_REAL_RESULT;
}

VectorRealResult::VectorRealResult(Element* parent, const Config::RealResultConfig& _config) :
    RealResult(parent, _config)
{
    type = ElementType::VECTOR_REAL_RESULT;
}

Element* VectorRealResult::Clone()
{
    return new VectorRealResult(*this);
}

Element* VectorRealResult::Create(Element* _parent)
{
    return new VectorRealResult(_parent);
}

void VectorRealResult::ToJson(rapidjson::Value& value, rapidjson::Document::AllocatorType& alloc)
{
    RealResult::ToJson(value, alloc);
}

Element* VectorRealResult::FromJson(Element* parent, Document* document, const rapidjson::Value::ConstObject& value, rapidjson::Document::AllocatorType& alloc)
{
    Config::RealResultConfig config;
    config.FromJson(value, alloc);
    auto* p = new VectorRealResult(parent, config);
    if (value.HasMember("with_angle_measure") && value["with_angle_measure"].IsBool())
        p->with_angle_measure = value["with_angle_measure"].GetBool();
    return p;
}

void VectorRealResult::Solve(const ParserString& expression)
{
    if (last_expression == expression && last_expression.Text() != U"")
        return;
    last_expression = expression;

    PutWaitingSymbol();

    solving_id = logical_id;
    //a fresh guid for every dispatched solve so that responses of the superseded solves of this element are ignored
    guid = boost::uuids::to_string(boost::uuids::random_generator()());
    last_solve_time = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    document->SolveVectorReal(logical_id, guid, GetCodeId(), config, !GetParent(1)->visible, last_expression.Text(),
        (delay && last_error_code != yutovo_solver::ErrorCode::SOLVER_RESTARTED_ERROR) ? document->config.solve_delay : 0);
    delay = true;
}

void VectorRealResult::PutResult(Result& result)
{
    ResultRow::PutResult(result);

    solving_id.clear();

    ElementPtr el = document->FindParent(id, ElementType::EQUATION);
    Equation* eq = (Equation*)el.get();
    eq->dependencies = result.dependencies;
    if (result.values.size() == 1)
        cast_units = result.values[0].cast_units;
    else
        cast_units.clear();

    last_error_code = result.error.error_code;
    if (result.error.error_code == yutovo_solver::ErrorCode::SOLVER_RESTARTED_ERROR)
    {
        eq->last_expression.Reset();
        return;
    }

    elements->Clear();
    if (result.error.error_code != yutovo_solver::ErrorCode::OK)
    {
        PutError(result.error); //put error message
    }
    else
    {
        document->RemoveErrorMarks(parent->parent->id, &eq->dependencies);

        if (result.values.size() == 1)
        {
            //a one-element vector is a scalar and renders without brackets
            std::string mantissa = result.values[0].value["mantissa"];
            std::string exponent = result.values[0].value["exponent"];
            AddNumber(mantissa);
            AddExponent(exponent);
            PutUnit(result.values[0]);
            if (config.show_angle_measure)
            {
                std::string angle_measure = AngleMeasureToString(result.values[0].angle_measure);
                with_angle_measure = !angle_measure.empty();
                if (!angle_measure.empty())
                    AddElement(ElementPtr(new CodeString(this, "(" + angle_measure + ")", GetStringFormat())));
            }
        }
        else if (!result.values.empty())
        {
            uint count = std::min<uint>((uint)result.values.size(), 100);
            ElementPtr matrix(new Matrix(this, true, count, 1));
            for (uint i = 0; i < count; ++i)
            {
                std::string mantissa = result.values[i].value["mantissa"];
                std::string exponent = result.values[i].value["exponent"];
                AddNumber(mantissa);
                AddExponent(exponent);
                PutUnit(result.values[i]);
                if (config.show_angle_measure)
                {
                    std::string angle_measure = AngleMeasureToString(result.values[i].angle_measure);
                    if (!angle_measure.empty())
                        AddElement(ElementPtr(new CodeString(this, "(" + angle_measure + ")", GetStringFormat())));
                }
                MoveCurRowElements(matrix->elements->Get(1 + i).get());
            }
            GetCurRow()->AddElement(matrix);
            PutVectorArrow(); //a vector result is shown with the arrow over the column
        }
    }

    if (elements->Count() > 0)
        elements->Get(0)->SetEditable(false);
    Remake(true);
    parent->Remake(true);
}

//VectorRationalResult

VectorRationalResult::VectorRationalResult(Document* _document) :
    RationalResult(_document)
{
    type = ElementType::VECTOR_RATIONAL_RESULT;
}

VectorRationalResult::VectorRationalResult(Element* parent) :
    RationalResult(parent)
{
    type = ElementType::VECTOR_RATIONAL_RESULT;
}

VectorRationalResult::VectorRationalResult(Element* parent, const Config::RationalResultConfig& _config) :
    RationalResult(parent, _config)
{
    type = ElementType::VECTOR_RATIONAL_RESULT;
}

Element* VectorRationalResult::Clone()
{
    return new VectorRationalResult(*this);
}

Element* VectorRationalResult::Create(Element* _parent)
{
    return new VectorRationalResult(_parent);
}

void VectorRationalResult::ToJson(rapidjson::Value& value, rapidjson::Document::AllocatorType& alloc)
{
    RationalResult::ToJson(value, alloc);
}

Element* VectorRationalResult::FromJson(Element* parent, Document* document, const rapidjson::Value::ConstObject& value, rapidjson::Document::AllocatorType& alloc)
{
    Config::RationalResultConfig config;
    config.FromJson(value, alloc);
    return new VectorRationalResult(parent, config);
}

void VectorRationalResult::Solve(const ParserString& expression)
{
    if (last_expression == expression && last_expression.Text() != U"")
        return;
    last_expression = expression;

    PutWaitingSymbol();

    solving_id = logical_id;
    //a fresh guid for every dispatched solve so that responses of the superseded solves of this element are ignored
    guid = boost::uuids::to_string(boost::uuids::random_generator()());
    last_solve_time = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    document->SolveVectorRational(logical_id, guid, GetCodeId(), config, !GetParent(1)->visible, last_expression.Text(),
        (delay && last_error_code != yutovo_solver::ErrorCode::SOLVER_RESTARTED_ERROR) ? document->config.solve_delay : 0);
    delay = true;
}

void VectorRationalResult::PutResult(Result& result)
{
    ResultRow::PutResult(result);

    solving_id.clear();
    unit_error = false;

    ElementPtr el = document->FindParent(id, ElementType::EQUATION);
    Equation* eq = (Equation*)el.get();
    eq->dependencies = result.dependencies;
    if (result.values.size() == 1)
        cast_units = result.values[0].cast_units;
    else
        cast_units.clear();

    last_error_code = result.error.error_code;
    if (result.error.error_code == yutovo_solver::ErrorCode::SOLVER_RESTARTED_ERROR)
    {
        eq->last_expression.Reset();
        return;
    }

    if (result.error.parser_error_code == yutovo_calculator::ParserExceptionCode::CannotCastToUnit && !config.unit.IsEmpty())
    {
        //try to resolve without casting to a unit
        config.unit = yutovo_calculator::Unit{};
        eq->last_expression.Reset();
        unit_error = true;
        document->ReSolve(eq->id);
        return;
    }

    elements->Clear();
    if (result.error.error_code != yutovo_solver::ErrorCode::OK)
    {
        PutError(result.error); //put error message
    }
    else
    {
        document->RemoveErrorMarks(parent->parent->id, &eq->dependencies);
        if (result.values.empty())
            return;

        auto add_value =
            [this](Value& value)
            {
                std::string integer = value.value["integer"];
                std::string numerator = value.value["numerator"];
                std::string denomerator = value.value["denomerator"];

                if (numerator[0] == '-')
                {
                    AddElement(ElementPtr(new Minus(this)));
                    numerator = numerator.substr(1, numerator.size() - 1);
                }

                if (!integer.empty())
                {
                    AddElement(ElementPtr(new CodeString(this, integer)));
                }

                if (numerator != "0")
                {
                    if (denomerator == "1")
                    {
                        AddElement(ElementPtr(new CodeString(this, numerator)));
                    }
                    else
                    {
                        Division* d = new Division(this);
                        AddElement(ElementPtr(d));
                        d->AddNumerator(ElementPtr(new CodeString(this, numerator)));
                        d->AddDenomerator(ElementPtr(new CodeString(this, denomerator)));
                    }
                }
                else if (integer.empty())
                {
                    AddNumber(numerator);
                }

                PutUnit(value);
            };

        if (result.values.size() == 1)
        {
            //a one-element vector is a scalar and renders without brackets
            add_value(result.values[0]);
        }
        else
        {
            uint count = std::min<uint>((uint)result.values.size(), 100);
            ElementPtr matrix(new Matrix(this, true, count, 1));
            for (uint i = 0; i < count; ++i)
            {
                add_value(result.values[i]);
                MoveCurRowElements(matrix->elements->Get(1 + i).get());
            }
            GetCurRow()->AddElement(matrix);
            PutVectorArrow(); //a vector result is shown with the arrow over the column
        }
    }

    if (elements->Count() > 0)
        elements->Get(0)->SetEditable(false);
    Remake(true);
    parent->Remake(true);
}

//VectorComplexResult

VectorComplexResult::VectorComplexResult(Document* _document) :
    ComplexResult(_document)
{
    type = ElementType::VECTOR_COMPLEX_RESULT;
}

VectorComplexResult::VectorComplexResult(Element* parent) :
    ComplexResult(parent)
{
    type = ElementType::VECTOR_COMPLEX_RESULT;
}

VectorComplexResult::VectorComplexResult(Element* parent, const Config::ComplexResultConfig& _config) :
    ComplexResult(parent, _config)
{
    type = ElementType::VECTOR_COMPLEX_RESULT;
}

Element* VectorComplexResult::Clone()
{
    return new VectorComplexResult(*this);
}

Element* VectorComplexResult::Create(Element* _parent)
{
    return new VectorComplexResult(_parent);
}

void VectorComplexResult::ToJson(rapidjson::Value& value, rapidjson::Document::AllocatorType& alloc)
{
    ComplexResult::ToJson(value, alloc);
}

Element* VectorComplexResult::FromJson(Element* parent, Document* document, const rapidjson::Value::ConstObject& value, rapidjson::Document::AllocatorType& alloc)
{
    Config::ComplexResultConfig config;
    config.FromJson(value, alloc);
    auto* p = new VectorComplexResult(parent, config);
    if (value.HasMember("with_angle_measure") && value["with_angle_measure"].IsBool())
        p->with_angle_measure = value["with_angle_measure"].GetBool();
    return p;
}

void VectorComplexResult::Solve(const ParserString& expression)
{
    if (last_expression == expression && last_expression.Text() != U"")
        return;
    last_expression = expression;

    PutWaitingSymbol();

    solving_id = logical_id;
    //a fresh guid for every dispatched solve so that responses of the superseded solves of this element are ignored
    guid = boost::uuids::to_string(boost::uuids::random_generator()());
    last_solve_time = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    document->SolveVectorComplex(logical_id, guid, GetCodeId(), config, !GetParent(1)->visible, last_expression.Text(),
        (delay && last_error_code != yutovo_solver::ErrorCode::SOLVER_RESTARTED_ERROR) ? document->config.solve_delay : 0);
    delay = true;
}

void VectorComplexResult::PutResult(Result& result)
{
    ResultRow::PutResult(result);

    solving_id.clear();

    ElementPtr el = document->FindParent(id, ElementType::EQUATION);
    Equation* eq = (Equation*)el.get();
    eq->dependencies = result.dependencies;

    last_error_code = result.error.error_code;
    if (result.error.error_code == yutovo_solver::ErrorCode::SOLVER_RESTARTED_ERROR)
    {
        eq->last_expression.Reset();
        return;
    }

    elements->Clear();
    if (result.error.error_code != yutovo_solver::ErrorCode::OK)
    {
        PutError(result.error); //put error message
    }
    else
    {
        document->RemoveErrorMarks(parent->parent->id, &eq->dependencies);

        auto add_value =
            [this](Value& value)
            {
                if (config.form == ComplexForm::Exponential || config.form == ComplexForm::Trigonometric)
                {
                    std::string mantissa = value.value["module_mantissa"];
                    std::string exponent = value.value["module_exponent"];

                    if (!mantissa.empty())
                        AddNumber(mantissa);
                    AddExponent(exponent);

                    mantissa = value.value["argument_mantissa"];
                    exponent = value.value["argument_exponent"];

                    if (config.form == ComplexForm::Exponential)
                    {
                        PowerPtr p(new Power(this));
                        p->AddBase(CodeStringPtr(new CodeString(p.get(), "e")));

                        if (!mantissa.empty())
                            p->AddExponent(ElementPtr(new CodeString(this, mantissa)));

                        AddExponent(p->elements->Get(2)->elements->Get(0).get(), exponent);

                        p->AddExponent(ElementPtr(new CodeString(this, document->config.language == yutovo_calculator::Language::Russian ? "j" : "i")));

                        AddElement(p);
                    }
                    else
                    {
                        AddElement(ElementPtr(new OpenBracket(this, ElementType::OPEN_ROUND_BRACKET)));

                        AddElement(ElementPtr(new CodeString(this, "cos")));
                        AddElement(ElementPtr(new OpenBracket(this, ElementType::OPEN_ROUND_BRACKET)));
                        AddNumber(mantissa);
                        AddExponent(exponent);
                        AddElement(ElementPtr(new CloseBracket(this, ElementType::CLOSE_ROUND_BRACKET)));

                        AddElement(ElementPtr(new Plus(this)));

                        AddElement(ElementPtr(new CodeString(this, document->config.language == yutovo_calculator::Language::Russian ? "j" : "i")));

                        AddElement(ElementPtr(new Multiply(this)));

                        AddElement(ElementPtr(new CodeString(this, "sin")));
                        AddElement(ElementPtr(new OpenBracket(this, ElementType::OPEN_ROUND_BRACKET)));
                        AddNumber(mantissa);
                        AddExponent(exponent);
                        AddElement(ElementPtr(new CloseBracket(this, ElementType::CLOSE_ROUND_BRACKET)));

                        AddElement(ElementPtr(new CloseBracket(this, ElementType::CLOSE_ROUND_BRACKET)));
                    }
                }
                else
                {
                    std::string re_mantissa = value.value["re_mantissa"];
                    std::string re_exponent = value.value["re_exponent"];

                    if (!re_mantissa.empty())
                        AddNumber(re_mantissa);
                    AddExponent(re_exponent);

                    std::string im_mantissa = value.value["im_mantissa"];
                    std::string im_exponent = value.value["im_exponent"];

                    if (!im_mantissa.empty())
                    {
                        if (im_mantissa[0] == '-')
                        {
                            AddElement(ElementPtr(new Minus(this)));
                            im_mantissa = im_mantissa.substr(1, im_mantissa.size() - 1);
                        }
                        else if (!re_mantissa.empty())
                            AddElement(ElementPtr(new Plus(this)));
                        AddNumber(im_mantissa);
                    }
                    if (!im_exponent.empty())
                        AddExponent(im_exponent);

                    if (!im_mantissa.empty() || !im_exponent.empty())
                        AddElement(ElementPtr(new CodeString(this, document->config.language == yutovo_calculator::Language::Russian ? "j" : "i")));

                    if (config.show_angle_measure)
                    {
                        std::string angle_measure = AngleMeasureToString(value.angle_measure);
                        with_angle_measure = !angle_measure.empty();
                        if (!angle_measure.empty())
                            AddElement(ElementPtr(new CodeString(this, "(" + angle_measure + ")", GetStringFormat())));
                    }
                }
            };

        if (result.values.size() == 1)
        {
            //a one-element vector is a scalar and renders without brackets
            add_value(result.values[0]);
        }
        else if (!result.values.empty())
        {
            uint count = std::min<uint>((uint)result.values.size(), 100);
            ElementPtr matrix(new Matrix(this, true, count, 1));
            for (uint i = 0; i < count; ++i)
            {
                add_value(result.values[i]);
                MoveCurRowElements(matrix->elements->Get(1 + i).get());
            }
            GetCurRow()->AddElement(matrix);
            PutVectorArrow(); //a vector result is shown with the arrow over the column
        }
    }

    for (int i = 0; i < elements->Count(); ++i)
        elements->Get(i)->SetEditable(false);
    Remake(true);
    parent->Remake(true);
}

//ErrorResult

ErrorResult::ErrorResult(Document* _document) :
    ResultRow(_document)
{
    type = ElementType::ERROR_RESULT;
}

ErrorResult::ErrorResult(Element* parent, const Error& error) :
    ResultRow(parent)
{
    type = ElementType::ERROR_RESULT;
    elements->Clear();

    ElementPtr row = GetCurRow();
    if (error.parser_error_code != yutovo_calculator::ParserExceptionCode::None)
        row->elements->Insert(ElementPtr(new CodeString(this, ErrorCodeToString(error.parser_error_code), true)), 0);
    else
        row->elements->Insert(ElementPtr(new CodeString(this, ErrorCodeToString(error.error_code), true)), 0);
}

//AutoResult

AutoResult::AutoResult(Document* _document) :
    ResultRow(_document),
    config(_document->config.auto_result)
{
    type = ElementType::AUTO_RESULT;
    remake_always = true;
}

AutoResult::AutoResult(Element* parent) :
    ResultRow(parent)
{
    type = ElementType::AUTO_RESULT;
    remake_always = true;

    if (parent)
        config = parent->document->config.auto_result;
}

AutoResult::AutoResult(Element* parent, const Config::AutoResultConfig& _config) :
    ResultRow(parent),
    config(_config)
{
    type = ElementType::AUTO_RESULT;
    remake_always = true;
}

Element* AutoResult::Clone()
{
    return new AutoResult(*this);
}

Element* AutoResult::Create(Element* _parent)
{
    return new AutoResult(_parent);
}

void AutoResult::ToJson(rapidjson::Value& value, rapidjson::Document::AllocatorType& alloc)
{
    ResultRow::ToJson(value, alloc);
    config.ToJson(value, alloc);
}

Element* AutoResult::FromJson(Element* parent, Document* document, const rapidjson::Value::ConstObject& value, rapidjson::Document::AllocatorType& alloc)
{
    Config::AutoResultConfig config;
    config.FromJson(value, alloc);
    return new AutoResult(parent, config);
}

void AutoResult::Solve(const ParserString& expression)
{
    if (last_expression == expression && last_expression.Text() != U"")
        return;
    last_expression = expression;

    PutWaitingSymbol();

    solving_id = logical_id;
    //a fresh guid for every dispatched solve so that responses of the superseded solves of this element are ignored
    guid = boost::uuids::to_string(boost::uuids::random_generator()());
    last_solve_time = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    document->Solve(logical_id, guid, GetCodeId(), config, !GetParent(1)->visible, last_expression.Text(), 
        (delay && last_error_code != yutovo_solver::ErrorCode::SOLVER_RESTARTED_ERROR && !unit_error) ? document->config.solve_delay : 0);
    delay = true;
}

void AutoResult::PutResult(Result& result)
{
    ResultRow::PutResult(result);

    solving_id.clear();
    unit_error = false;

    ElementPtr el = document->FindParent(id, ElementType::EQUATION);
    Equation* eq = (Equation*)el.get();
    eq->dependencies = result.dependencies;

    last_error_code = result.error.error_code;
    if (result.error.error_code == yutovo_solver::ErrorCode::SOLVER_RESTARTED_ERROR)
    {
        eq->last_expression.Reset();
        return;
    }

    if (result.error.parser_error_code == yutovo_calculator::ParserExceptionCode::CannotCastToUnit && 
        !config.real_result.unit.IsEmpty() && !config.rational_result.unit.IsEmpty())
    {
        //try to resolve without casting to a unit
        config.real_result.unit = yutovo_calculator::Unit{};
        config.rational_result.unit = yutovo_calculator::Unit{};
        eq->last_expression.Reset();
        unit_error = true;
        document->ReSolve(eq->id);
        return;
    }

    elements->Clear();
    if (result.error.error_code != yutovo_solver::ErrorCode::OK)
        PutError(result.error); //put error message
    else
    {
        document->RemoveErrorMarks(parent->parent->id, &eq->dependencies);
        //put element of returned result type
        ResultPtr result_row;
        switch (result.type)
        {
        case ResultType::REAL:
            result_row.reset(new RealResult(this));
            break;
        case ResultType::INTEGER:
            result_row.reset(new IntegerResult(this));
            break;
        case ResultType::RATIONAL:
            result_row.reset(new RationalResult(this));
            break;
        case ResultType::COMPLEX:
            result_row.reset(new ComplexResult(this, config.complex_result));
            break;
        case ResultType::ARRAY_REAL:
            result_row.reset(new ArrayRealResult(this));
            break;
        case ResultType::SYMBOLIC_REAL:
            result_row.reset(new SymbolicRealResult(this));
            break;
        case ResultType::SYMBOLIC_RATIONAL:
            result_row.reset(new SymbolicRationalResult(this));
            break;
        case ResultType::SYMBOLIC_COMPLEX:
            result_row.reset(new SymbolicComplexResult(this, config.complex_result));
            break;
        case ResultType::VECTOR_REAL:
            result_row.reset(new VectorRealResult(this, config.real_result));
            break;
        case ResultType::VECTOR_RATIONAL:
            result_row.reset(new VectorRationalResult(this, config.rational_result));
            break;
        case ResultType::VECTOR_COMPLEX:
            result_row.reset(new VectorComplexResult(this, config.complex_result));
            break;
        default:
            return;
        }
        elements->Add(result_row);
        result_row->PutResult(result);
    }

    if (elements->Count() > 0)
        elements->Get(0)->SetEditable(false);
    Remake(true);
    parent->Remake(true);
}

void AutoResult::BeforeReplace()
{
    replacing = true;
}

void AutoResult::AfterReplace()
{
    replacing = false;
    if (FindParent(ElementType::EQUATION) != ElementId{})
        return;

    //move the child elements outside
    SetEditable(true);
    int pos = parent->elements->GetChildPos(id) + 1;
    for (int i = 0; i < elements->Count(); ++i)
    {
        auto el = elements->Get(i);
        for (int j = 0; j < el->elements->Count();)
        {
            auto ch = el->elements->Get(j);
            parent->elements->Move(ch, pos++);
        }
    }
    parent->elements->Remove(id);
}

void AutoResult::BeforePaste()
{
    //move child elements outside and remove this element
    int c = parent->elements->Count();
    for (int i = 0; i < elements->Count(); ++i)
        for (int j = 0; j < elements->Get(i)->elements->Count(); ++j)
        {
            auto _el = elements->Get(i)->elements->Get(j);
            if (_el)
                parent->elements->Move(_el, c + j);
        }
    parent->elements->RemoveAt(c - 1, 1);
}

bool AutoResult::SetConfig(const int precision, const int exp, const AngleMeasure default_angle_measure, const AngleMeasure result_angle_measure)
{
    if (precision != -1 && config.real_result.precision != precision)
        config.real_result.precision = precision;
    if (exp != -1 && config.real_result.exp != exp)
        config.real_result.exp = exp;
    if (default_angle_measure != AngleMeasure::None && config.real_result.default_angle_measure != default_angle_measure)
    {
        config.real_result.default_angle_measure = default_angle_measure;
        config.complex_result.default_angle_measure = default_angle_measure;
    }
    if (result_angle_measure != AngleMeasure::None && config.real_result.result_angle_measure != result_angle_measure)
    {
        config.real_result.result_angle_measure = result_angle_measure;
        config.complex_result.result_angle_measure = result_angle_measure;
    }
    
    ParserString expr = last_expression;
    last_expression.Reset();
    Solve(expr);
    return true;
}

bool AutoResult::SetConfig(Notation default_notation, Notation result_notation)
{
    if (config.integer_result.default_notation == default_notation && config.integer_result.result_notation == result_notation)
        return false;
    
    config.integer_result.default_notation = default_notation;
    config.integer_result.result_notation = result_notation;

    ParserString expr = last_expression;
    last_expression.Reset();
    Solve(expr);
    return true;
}

bool AutoResult::SetConfig(FractionForm fraction_form)
{
    if (config.rational_result.fraction_form == fraction_form)
        return false;
    
    config.rational_result.fraction_form = fraction_form;
    
    ParserString expr = last_expression;
    last_expression.Reset();
    Solve(expr);
    return true;
}

bool AutoResult::SetConfig(const int precision, const int exp, const AngleMeasure default_angle_measure, const AngleMeasure result_angle_measure, 
    ComplexForm form, uint max_count)
{
    if (precision != -1 && config.complex_result.precision != precision)
        config.complex_result.precision = precision;
    if (exp != -1 && config.complex_result.exp != exp)
        config.complex_result.exp = exp;
    if (default_angle_measure != AngleMeasure::None && config.complex_result.default_angle_measure != default_angle_measure)
        config.complex_result.default_angle_measure = default_angle_measure;
    if (result_angle_measure != AngleMeasure::None && config.complex_result.result_angle_measure != result_angle_measure)
        config.complex_result.result_angle_measure = result_angle_measure;
    config.complex_result.form = form;
    config.complex_result.max_count = max_count;
    
    ParserString expr = last_expression;
    last_expression.Reset();
    Solve(expr);
    return true;
}

bool AutoResult::SetConfig(ComplexForm form)
{
    if (config.complex_result.form == form)
        return false;

    config.complex_result.form = form;
    ParserString expr = last_expression;
    last_expression.Reset();
    Solve(expr);
    return true;
}

bool AutoResult::SetConfig(const yutovo_calculator::Unit& unit)
{
    if (config.real_result.unit == unit && config.rational_result.unit == unit)
        return false;
    
    config.real_result.unit = unit;
    config.rational_result.unit = unit;
    ParserString expr = last_expression;
    last_expression.Reset();
    Solve(expr);
    return true;
}

ResultType AutoResult::GetResultType()
{
    if (elements->Count() == 0)
        return ResultType::NONE;
    switch (elements->Get(0)->type)
    {
    case ElementType::REAL_RESULT:
        return ResultType::REAL;
    case ElementType::INTEGER_RESULT:
        return ResultType::INTEGER;
    case ElementType::RATIONAL_RESULT:
        return ResultType::RATIONAL;
    case ElementType::COMPLEX_RESULT:
        return ResultType::COMPLEX;
    case ElementType::ARRAY_REAL_RESULT:
        return ResultType::ARRAY_REAL;
    case ElementType::SYMBOLIC_REAL_RESULT:
        return ResultType::SYMBOLIC_REAL;
    case ElementType::SYMBOLIC_RATIONAL_RESULT:
        return ResultType::SYMBOLIC_RATIONAL;
    case ElementType::SYMBOLIC_COMPLEX_RESULT:
        return ResultType::SYMBOLIC_COMPLEX;
    case ElementType::VECTOR_REAL_RESULT:
        return ResultType::VECTOR_REAL;
    case ElementType::VECTOR_RATIONAL_RESULT:
        return ResultType::VECTOR_RATIONAL;
    case ElementType::VECTOR_COMPLEX_RESULT:
        return ResultType::VECTOR_COMPLEX;
    case ElementType::ERROR_RESULT:
        return ResultType::AUTO;
    default:
        assert(false);
    }
    return ResultType::AUTO;
}

void AutoResult::GetCastUnits(std::vector<yutovo_calculator::Unit>& cast_units)
{
    if (elements->Count() == 0)
        return;
    auto el = elements->Get(0);
    switch (el->type)
    {
    case ElementType::REAL_RESULT:
        cast_units = dynamic_cast<RealResult*>(el.get())->cast_units;
        break;
    case ElementType::RATIONAL_RESULT:
        cast_units = dynamic_cast<RationalResult*>(el.get())->cast_units;
        break;
    default:
        break;
    }
}

std::string AutoResult::ToHtml() const
{
    if (hidden)
        return ResultRow::ToHtml(); //the collapsed "Show result" box
    if (elements->Count() > 0)
        return elements->Get(0)->ToHtml();
    return "<mrow></mrow>";
}

}
