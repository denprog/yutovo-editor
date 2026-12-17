/*
 * Yutovo Editor
 * Copyright (C) 2022-2026 Yutovo developers. All rights reserved.
 * This file is a part of the Yutovo project
 * SPDX-License-Identifier: GPL-3.0-only
 */

#ifndef __SYSTEM_FORMULA_H__
#define __SYSTEM_FORMULA_H__

#include "formula.h"
#include "shape.h"
#include "code_paragraphs_block.h"

namespace yutovo
{

//System - several equation rows behind a stretching left curly brace
class System : public Formula
{
public:
    System(Element* _parent, bool with_init = true);
    System(Document* _document, bool with_init = true);
    System(const System& source);

    virtual Element* Clone();

    virtual Element* Create(Element* _parent);

    static Element* FromJson(Element* parent, Document* document, const rapidjson::Value::ConstObject& value,
        rapidjson::Document::AllocatorType& alloc);

    virtual bool AfterFromJson();

    void Init();

    virtual void Draw() const;
    virtual bool Remake(bool with_elements = false);

    virtual bool AfterInsert(bool with_undo);

    virtual bool GetFirstCaretState(CaretState& caret_state, Selection* select);

    virtual void LogicalIdChanged(const LogicalId& last_id);

    virtual void BeforeDelete();

    virtual void Solve();
    virtual void ReSolve(bool if_error = false, bool force = false);
    void PutResult(Result& result);

    virtual bool Depends(const std::string& identifier);

    bool IsPartOfFormula() const;

    virtual std::string ToHtml() const;
    virtual std::u32string ToText() const;
    virtual void ToParserString(ParserString& str);

protected:
    friend class ResultTask;

    Shape* GetShape() const;
    CodeParagraphsBlock<>* GetBlock() const;

    std::string guid;
    ParserString last_expression;
    Dependencies dependencies;

    bool last_error = false;

    static const std::string family_name;
    static const std::u32string brace;
    static const std::string brace_str;

    StringFormatPtr brace_format;
};

}

#endif
