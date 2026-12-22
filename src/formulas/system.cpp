/*
 * Yutovo Editor
 * Copyright (C) 2022-2026 Yutovo developers. All rights reserved.
 * This file is a part of the Yutovo project
 * SPDX-License-Identifier: GPL-3.0-only
 */

#include "system.h"
#include "code_paragraph.h"
#include "code_block.h"
#include "../document.h"
#ifdef min
#undef min
#endif
#include <boost/uuid/uuid.hpp>
#include <boost/uuid/uuid_generators.hpp>
#include <boost/uuid/uuid_io.hpp>

namespace yutovo
{

//System

const std::string System::family_name = "Arial";
const std::u32string System::brace = U"{";
const std::string System::brace_str = "{";

System::System(Element* _parent, bool with_init) :
    Formula(_parent)
{
    type = ElementType::SYSTEM;
    remake_always = true;
    guid = boost::uuids::to_string(boost::uuids::random_generator()());
    if (with_init)
        Init();
}

System::System(Document* _document, bool with_init) :
    Formula(_document)
{
    type = ElementType::SYSTEM;
    remake_always = true;
    guid = boost::uuids::to_string(boost::uuids::random_generator()());
    if (with_init)
        Init();
}

System::System(const System& source) :
    Formula(source),
    guid(source.guid),
    dependencies(source.dependencies)
{
    if (document->moving_element)
        last_expression = source.last_expression;
}

Element* System::Clone()
{
    return new System(*this);
}

Element* System::Create(Element* _parent)
{
    return new System(_parent);
}

Element* System::FromJson(Element* parent, Document* document, const rapidjson::Value::ConstObject& value,
    rapidjson::Document::AllocatorType& alloc)
{
    if (parent)
        return new System(parent, false);
    return new System(document, false);
}

bool System::AfterFromJson()
{
    if (elements->Count() != 2)
        return false;
    if (elements->Get(0)->type != ElementType::SHAPE || elements->Get(1)->type != ElementType::CODE_PARAGRAPHS_BLOCK)
        return false;
    if (elements->Get(1)->elements->Count() == 0)
        elements->Get(1)->AddEmptyElement();

    UpdateLevel(level);
    return true;
}

void System::Init()
{
    if (elements->Count() == 0)
    {
        ElementPtr left(new Shape(this));
        left->editable = false;
        elements->Add(left);
        elements->Add(ElementPtr(new CodeParagraphsBlock<>(this, true))); //the rows of the equations
    }
    GetShape()->can_merge = false;
    UpdateLevel(level);
}

Shape* System::GetShape() const
{
    return (Shape*)elements->Get(0).get();
}

CodeParagraphsBlock<>* System::GetBlock() const
{
    return (CodeParagraphsBlock<>*)elements->Get(1).get();
}

void System::Draw() const
{
    Color color = document->selection.IsSelected(id) ? GetBackgroundColor() : document->config.shapes_color;
    Color bg_color = document->selection.IsSelected(id) ? document->config.bg_selection_color : GetBackgroundColor();

    GetShape()->draw_func =
        [&](const Rect& r)
        {
            if (brace_format)
                window->DrawText(brace_str, brace_format, r, color, bg_color, false);
        };

    if (document->selection.IsSelected(id))
    {
        Rect abs_rect = GetAbsoluteRect();
        parent->window->DrawFillRect(abs_rect.left, abs_rect.top, abs_rect.width, abs_rect.height, document->config.bg_selection_color);
    }

    Formula::Draw();
}

bool System::Remake(bool with_elements)
{
    UpdateLevel(level);

    bool changed = Formula::Remake(with_elements);

    auto* shape = GetShape();
    auto* block = GetBlock();
    if (!block)
        return changed;

    //the brace stretches over the whole block of the rows
    const int brace_h = block->rect.height + block->rect.height / 4 + std::max(4, (int)std::round(4 * document->config.scale));
    Size s;
    int shape_baseline = 0;
    int size = window->GetSymbolSize(brace.front(), brace_h, family_name, s, shape_baseline);
    if (size != 0)
    {
        shape->rect.SetRect(0, 0, s.width, s.height);
        brace_format = document->GetStringFormat(family_name, size, false, false, false, false, false, false, Color::Black(),
            Color::White(), Color::Blue());
    }

    const int brace_gap = std::max(2, (int)std::round(2 * document->config.scale));
    //the block is centered on the ink center of the brace (7/12 of its line box, like the matrix brackets),
    //so the visible glyph frames the whole block
    block->rect.Move(shape->rect.width + brace_gap, std::max(0, shape->rect.height * 7 / 12 - block->rect.height / 2));

    baseline = block->rect.top + block->rect.height / 2;

    UpdateRect();

    if (rect != last_rect)
    {
        last_rect = rect;
        return true;
    }
    return changed;
}

bool System::AfterInsert(bool with_undo)
{
    //the caret starts in the first row of the system
    CaretState c;
    if (GetBlock()->GetFirstCaretState(c, nullptr))
        caret->SetState(c);
    return true;
}

bool System::GetFirstCaretState(CaretState& caret_state, Selection* select)
{
    //the brace is not a caret stop - entering the system starts in the first row
    return GetBlock()->GetFirstCaretState(caret_state, select);
}

//A system of a whole code row is a statement of the document, a system inside a formula or a text block is an operand
bool System::IsPartOfFormula() const
{
    return !parent || parent->type != ElementType::CODE_ROW || !parent->parent || parent->parent->type != ElementType::CODE_PARAGRAPH ||
        !parent->parent->parent || parent->parent->parent->type == ElementType::CODE_PARAGRAPHS_BLOCK;
}

void System::LogicalIdChanged(const LogicalId& last_id)
{
    Formula::LogicalIdChanged(last_id);
    if (last_id.empty() || last_expression.Text().empty())
        return;
    auto code = document->FindParent(id, ElementType::CODE_BLOCK);
    if (!code)
        return;

    //move the equations in the solver; a system moved inside a formula stops being a statement
    document->RemoveIdentifier(last_id, dynamic_cast<CodeBlock*>(code.get())->code_id, U"", document->config.solve_delay);
    if (!IsPartOfFormula())
    {
        ParserString expr;
        ToParserString(expr);
        document->SetIdentifier(logical_id, guid, dynamic_cast<CodeBlock*>(code.get())->code_id, document->config.auto_result, !GetParent(1)->visible,
            ToText(), expr.Text(), document->config.solve_delay);
    }
    else
    {
        last_expression.Reset();
        //the system stops being a statement, the rows depending on its names are re-solved directly
        for (const auto& dependency : dependencies)
            document->ReSolveDependencies(last_id, ToUtfString(dependency));
    }
}

void System::BeforeDelete()
{
    if (!id.empty() && !IsPartOfFormula() && !document->moving_element)
    {
        auto code = document->FindParent(id, ElementType::CODE_BLOCK);
        if (code)
        {
            document->RemoveIdentifier(logical_id, dynamic_cast<CodeBlock*>(code.get())->code_id, U"", document->config.solve_delay);
            for (const auto& dependency : dependencies)
                document->ReSolveDependencies(logical_id, ToUtfString(dependency));
        }
    }
}

void System::Solve()
{
    if (IsPartOfFormula())
    {
        Element::Solve(); //re-solve the enclosing formula
        return;
    }

    Formula::Solve();

    ParserString str;
    ToParserString(str);
    if (last_expression != str)
        document->AddResolveElement(logical_id);
}

void System::ReSolve(bool if_error, bool force)
{
    if (IsPartOfFormula())
        return;

    document->RemoveErrorMarks(id);
    if (if_error && !last_error)
        return;
    //an incomplete row withdraws the remembered equations, so an earlier statement counts as a change too
    bool had_expression = last_expression.Length() != 0;
    last_expression.Reset();

    ParserString expr;
    ToParserString(expr);
    if (last_expression != expr || had_expression)
    {
        auto code = document->FindParent(id, ElementType::CODE_BLOCK);
        if (!code)
            return;
        if (expr.Text().empty())
        {
            //the equations define no identifier: an incomplete row withdraws the remembered equations,
            //the rows depending on their names are re-solved directly
            document->RemoveIdentifier(logical_id, dynamic_cast<CodeBlock*>(code.get())->code_id, U"", document->config.solve_delay);
            for (const auto& dependency : dependencies)
                document->ReSolveDependencies(logical_id, ToUtfString(dependency));
        }
        else
        {
            document->RemoveIdentifier(logical_id, dynamic_cast<CodeBlock*>(code.get())->code_id, U"", document->config.solve_delay);
            document->SetIdentifier(logical_id, guid, dynamic_cast<CodeBlock*>(code.get())->code_id, document->config.auto_result, !GetParent(1)->visible,
                ToText(), expr.Text(), document->config.solve_delay);
            last_expression = expr;
        }
    }
    Element::ReSolve(if_error, force);
}

void System::PutResult(Result& result)
{
    last_error = result.error.error_code != ErrorCode::OK;
    dependencies = result.dependencies;
    //the equations define no identifier, the rows depending on the equations' names are re-solved directly
    for (const auto& dependency : dependencies)
        document->ReSolveDependencies(logical_id, ToUtfString(dependency));
    Remake(true);
}

bool System::Depends(const std::string& identifier)
{
    return Formula::MatchDependency(dependencies, identifier);
}

std::string System::ToHtml() const
{
    if (elements->Count() != 2)
        return "";

    std::string s = "<mo>{</mo><mtable>";
    for (int i = 0; i < GetBlock()->elements->Count(); ++i)
        s += "<mtr><mtd>" + GetBlock()->elements->Get(i)->ToHtml() + "</mtd></mtr>";
    s += "</mtable>";
    return s;
}

std::u32string System::ToText() const
{
    if (elements->Count() != 2)
        return U"";

    std::u32string s = U"{";
    for (int i = 0; i < GetBlock()->elements->Count(); ++i)
    {
        if (i > 0)
            s += U",";
        s += GetBlock()->elements->Get(i)->ToText();
    }
    s += U"}";
    return s;
}

void System::ToParserString(ParserString& str)
{
    if (elements->Count() != 2)
        return;

    //an empty row takes no part in the system while editing, a fully empty system changes nothing
    std::vector<ParserString> rows;
    for (int i = 0; i < GetBlock()->elements->Count(); ++i)
    {
        ParserString row;
        GetBlock()->elements->Get(i)->ToParserString(row);
        if (!row.Text().empty())
            rows.push_back(row);
    }
    if (rows.empty())
        return;

    int start = str.Length();
    str.Add(id, U"(");
    for (size_t i = 0; i < rows.size(); ++i)
    {
        if (i > 0)
            str.Add(id, U",");
        str.Add(rows[i]);
    }
    str.Add(id, U")");
    str.Annotate(id, start, str.Length() - start);
}

}
