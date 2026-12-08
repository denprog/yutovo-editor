/*
 * Yutovo Editor
 * Copyright (C) 2022-2026 Yutovo developers. All rights reserved.
 * This file is a part of the Yutovo project
 * SPDX-License-Identifier: GPL-3.0-only
 */

#ifndef __RESULT_H__
#define __RESULT_H__

#include "code_column.h"
#include "yutovo-calculator/parser_exception.h"
#include <variant>

namespace yutovo
{

class ResultRow : public CodeColumn
{
public:
    ResultRow(Document* _document);
    ResultRow(Element* parent);
    ResultRow(const ResultRow& source) = default;

    virtual bool Remake(bool with_elements = false);

    virtual void ToJson(rapidjson::Value& value, rapidjson::Document::AllocatorType& alloc);

    virtual void Draw() const;
    virtual void UpdateRect(bool with_elements = true);
    virtual void UpdateDrawRect();

    virtual bool GetFirstCaretState(CaretState& caret_state, Selection* select);
    virtual bool GetLastCaretState(CaretState& caret_state, Selection* select);
    virtual bool HasCaretState();
    virtual bool HasLastCaretState();
    virtual bool GetNearestCaretState(const int x, const int y, CaretState& caret_state);
    virtual bool GetElementAtCoords(const int x, const int y, const int margin, ElementId& _id);

    virtual bool MouseLButtonHold(const int x, const int y, MouseHoldType& hold_type, ElementId& hold_id);

    virtual std::string ToHtml() const;

    virtual void Solve(const ParserString& expression);

    virtual void PutWaitingSymbol();
    virtual void PutResult(Result& result);
    virtual void PutError(const Error& error);

    virtual void Reset();

    virtual void BeforeReplace();
    virtual void AfterReplace();

    virtual void BeforePaste();
    virtual void BeforeDelete();

    virtual void LogicalIdChanged(const LogicalId& last_id);

    virtual void AddElement(ElementPtr element);

    bool IsHidden() const;

    void SetHidden(bool value); //the document task and undo apply the state, the loaded value comes from json
    
    void PutUnit(const Value& value);
    void PutVectorArrow();
    void MoveCurRowElements(Element* row);
    void AddExponent(Element* parent, const std::string& exponent);
    void AddExponent(const std::string& exponent);
    void AddNumber(const std::string& number);
    void AddOpenSquareBracket();
    void AddCloseSquareBracket();
    void AddComma();

    void AddResult();

    void AddSymbolicElements(const std::string& expr);
    void AddSymbolicElements(Element* parent, const std::string& expr, int depth = 0);

    static constexpr int max_symbolic_depth = 100;

    bool AddJsonElements(const std::string& json_str);

    void RemoveExtraBrackets(Element* parent);

protected:
    ElementPtr GetCurRow();
    int GetCodeId();

public:
    yutovo_solver::ErrorCode last_error_code = yutovo_solver::ErrorCode::OK;
    uint64_t last_solve_time = 0; //the dispatch time of the latest solve, results of older solves are ignored

protected:
    ParserString last_expression;

    bool delay = false; //don't delay on the first calculation
    bool next_result = false;
    bool solving = false;
    bool replacing = false;
    bool unit_error = false;
    bool hidden = false;

    LogicalId solving_id;
    std::string guid;
    bool label_translated = false;
    std::u32string label = U"Show result"; //the translated label drawn in the hidden state
};

typedef std::shared_ptr<ResultRow> ResultPtr;

class RealResult : public ResultRow
{
public:
    RealResult(Document* _document);
    RealResult(Element* parent);
    RealResult(Element* parent, const Config::RealResultConfig& _config);
    RealResult(const RealResult& source) = default;

    virtual Element* Clone();

    virtual Element* Create(Element* _parent);

    virtual void ToJson(rapidjson::Value& value, rapidjson::Document::AllocatorType& alloc);
    static Element* FromJson(Element* parent, Document* document, const rapidjson::Value::ConstObject& value, rapidjson::Document::AllocatorType& alloc);

    virtual void Solve(const ParserString& expression);

    virtual void PutResult(Result& result);

    bool SetConfig(const int precision, const int exp, const AngleMeasure default_angle_measure, const AngleMeasure result_angle_measure);
    bool SetConfig(const yutovo_calculator::Unit& unit);

public:
    Config::RealResultConfig config;
    std::vector<yutovo_calculator::Unit> cast_units;
    bool with_angle_measure = false;
};

class IntegerResult : public ResultRow
{
public:
    IntegerResult(Document* _document);
    IntegerResult(Element* parent);
    IntegerResult(Element* parent, const Config::IntegerResultConfig& _config);
    IntegerResult(const IntegerResult& source) = default;

    virtual Element* Clone();

    virtual Element* Create(Element* _parent);

    virtual void ToJson(rapidjson::Value& value, rapidjson::Document::AllocatorType& alloc);
    static Element* FromJson(Element* parent, Document* document, const rapidjson::Value::ConstObject& value, rapidjson::Document::AllocatorType& alloc);

    virtual void Solve(const ParserString& expression);

    virtual void PutResult(Result& result);

    bool SetConfig(Notation default_notation, Notation result_notation);

public:
    Config::IntegerResultConfig config;
    bool with_notation = false;
};

class RationalResult : public ResultRow
{
public:
    RationalResult(Document* _document);
    RationalResult(Element* parent);
    RationalResult(Element* parent, const Config::RationalResultConfig& _config);
    RationalResult(const RationalResult& source) = default;

    virtual Element* Clone();

    virtual Element* Create(Element* _parent);

    virtual void ToJson(rapidjson::Value& value, rapidjson::Document::AllocatorType& alloc);
    static Element* FromJson(Element* parent, Document* document, const rapidjson::Value::ConstObject& value, rapidjson::Document::AllocatorType& alloc);

    virtual void Solve(const ParserString& expression);

    virtual void PutResult(Result& result);

    bool SetConfig(FractionForm fraction_form);
    bool SetConfig(const yutovo_calculator::Unit& unit);

public:
    Config::RationalResultConfig config;
    std::vector<yutovo_calculator::Unit> cast_units;
};

class ComplexResult : public ResultRow
{
public:
    ComplexResult(Document* _document);
    ComplexResult(Element* parent);
    ComplexResult(Element* parent, const Config::ComplexResultConfig& _config);
    ComplexResult(const ComplexResult& source) = default;

    virtual Element* Clone();

    virtual Element* Create(Element* _parent);

    virtual void ToJson(rapidjson::Value& value, rapidjson::Document::AllocatorType& alloc);
    static Element* FromJson(Element* parent, Document* document, const rapidjson::Value::ConstObject& value, rapidjson::Document::AllocatorType& alloc);

    virtual void Solve(const ParserString& expression);

    virtual void PutResult(Result& result);

    bool SetConfig(const int precision, const int exp, const AngleMeasure default_angle_measure, const AngleMeasure result_angle_measure);
    bool SetConfig(const int precision, const int exp, const AngleMeasure default_angle_measure, const AngleMeasure result_angle_measure, 
        ComplexForm form, uint max_count);
    bool SetConfig(ComplexForm form);

public:
    Config::ComplexResultConfig config;
    bool with_angle_measure = false;
};

class ArrayRealResult : public ResultRow
{
public:
    ArrayRealResult(Document* _document);
    ArrayRealResult(Element* parent);
    ArrayRealResult(Element* parent, const Config::ArrayRealResultConfig& _config);
    ArrayRealResult(const ArrayRealResult& source) = default;

    virtual Element* Clone();

    virtual Element* Create(Element* _parent);

    virtual void ToJson(rapidjson::Value& value, rapidjson::Document::AllocatorType& alloc);
    static Element* FromJson(Element* parent, Document* document, const rapidjson::Value::ConstObject& value, rapidjson::Document::AllocatorType& alloc);

    virtual void Solve(const ParserString& expression);

    virtual void PutResult(Result& result);

    bool SetConfig(const int precision, const int exp, const AngleMeasure default_angle_measure, const AngleMeasure result_angle_measure);
    bool SetConfig(const yutovo_calculator::Unit& unit);

public:
    Config::ArrayRealResultConfig config;
    std::vector<yutovo_calculator::Unit> cast_units;
    bool with_angle_measure = false;
};

class SymbolicRealResult : public RealResult
{
public:
    SymbolicRealResult(Document* _document);
    SymbolicRealResult(Element* parent);
    SymbolicRealResult(Element* parent, const Config::RealResultConfig& _config);
    SymbolicRealResult(const SymbolicRealResult& source) = default;

    virtual Element* Clone();
    virtual Element* Create(Element* _parent);

    virtual void ToJson(rapidjson::Value& value, rapidjson::Document::AllocatorType& alloc);
    static Element* FromJson(Element* parent, Document* document, const rapidjson::Value::ConstObject& value, rapidjson::Document::AllocatorType& alloc);

    virtual void Solve(const ParserString& expression);

    virtual void PutResult(Result& result);
};

class SymbolicRationalResult : public RationalResult
{
public:
    SymbolicRationalResult(Document* _document);
    SymbolicRationalResult(Element* parent);
    SymbolicRationalResult(Element* parent, const Config::RationalResultConfig& _config);
    SymbolicRationalResult(const SymbolicRationalResult& source) = default;

    virtual Element* Clone();

    virtual Element* Create(Element* _parent);

    virtual void ToJson(rapidjson::Value& value, rapidjson::Document::AllocatorType& alloc);
    static Element* FromJson(Element* parent, Document* document, const rapidjson::Value::ConstObject& value, rapidjson::Document::AllocatorType& alloc);

    virtual void Solve(const ParserString& expression);

    virtual void PutResult(Result& result);
};

class SymbolicComplexResult : public ComplexResult
{
public:
    SymbolicComplexResult(Document* _document);
    SymbolicComplexResult(Element* parent);
    SymbolicComplexResult(Element* parent, const Config::ComplexResultConfig& _config);
    SymbolicComplexResult(const SymbolicComplexResult& source) = default;

    virtual Element* Clone();

    virtual Element* Create(Element* _parent);

    virtual void ToJson(rapidjson::Value& value, rapidjson::Document::AllocatorType& alloc);
    static Element* FromJson(Element* parent, Document* document, const rapidjson::Value::ConstObject& value, rapidjson::Document::AllocatorType& alloc);

    virtual void Solve(const ParserString& expression);

    virtual void PutResult(Result& result);
};

class VectorRealResult : public RealResult
{
public:
    VectorRealResult(Document* _document);
    VectorRealResult(Element* parent);
    VectorRealResult(Element* parent, const Config::RealResultConfig& _config);
    VectorRealResult(const VectorRealResult& source) = default;

    virtual Element* Clone();

    virtual Element* Create(Element* _parent);

    virtual void ToJson(rapidjson::Value& value, rapidjson::Document::AllocatorType& alloc);
    static Element* FromJson(Element* parent, Document* document, const rapidjson::Value::ConstObject& value, rapidjson::Document::AllocatorType& alloc);

    virtual void Solve(const ParserString& expression);

    virtual void PutResult(Result& result);
};

class VectorRationalResult : public RationalResult
{
public:
    VectorRationalResult(Document* _document);
    VectorRationalResult(Element* parent);
    VectorRationalResult(Element* parent, const Config::RationalResultConfig& _config);
    VectorRationalResult(const VectorRationalResult& source) = default;

    virtual Element* Clone();

    virtual Element* Create(Element* _parent);

    virtual void ToJson(rapidjson::Value& value, rapidjson::Document::AllocatorType& alloc);
    static Element* FromJson(Element* parent, Document* document, const rapidjson::Value::ConstObject& value, rapidjson::Document::AllocatorType& alloc);

    virtual void Solve(const ParserString& expression);

    virtual void PutResult(Result& result);
};

class VectorComplexResult : public ComplexResult
{
public:
    VectorComplexResult(Document* _document);
    VectorComplexResult(Element* parent);
    VectorComplexResult(Element* parent, const Config::ComplexResultConfig& _config);
    VectorComplexResult(const VectorComplexResult& source) = default;

    virtual Element* Clone();

    virtual Element* Create(Element* _parent);

    virtual void ToJson(rapidjson::Value& value, rapidjson::Document::AllocatorType& alloc);
    static Element* FromJson(Element* parent, Document* document, const rapidjson::Value::ConstObject& value, rapidjson::Document::AllocatorType& alloc);

    virtual void Solve(const ParserString& expression);

    virtual void PutResult(Result& result);
};

class ErrorResult : public ResultRow
{
public:
    ErrorResult(Document* _document);
    ErrorResult(Element* parent, const Error& error);
    ErrorResult(const ErrorResult& source) = default;
};

class AutoResult : public ResultRow
{
public:
    AutoResult(Document* _document);
    AutoResult(Element* parent);
    AutoResult(Element* parent, const Config::AutoResultConfig& _config);
    AutoResult(const AutoResult& source) = default;

    virtual Element* Clone();

    virtual Element* Create(Element* _parent);

    virtual void ToJson(rapidjson::Value& value, rapidjson::Document::AllocatorType& alloc);
    static Element* FromJson(Element* parent, Document* document, const rapidjson::Value::ConstObject& value, rapidjson::Document::AllocatorType& alloc);

    virtual void Solve(const ParserString& expression);

    virtual void PutResult(Result& result);

    virtual void BeforeReplace();
    virtual void AfterReplace();

    virtual void BeforePaste();

    bool SetConfig(const int precision, const int exp, const AngleMeasure default_angle_measure, const AngleMeasure result_angle_measure);
    bool SetConfig(Notation default_notation, Notation result_notation);
    bool SetConfig(FractionForm fraction_form);
    bool SetConfig(const int precision, const int exp, const AngleMeasure default_angle_measure, const AngleMeasure result_angle_measure, 
        ComplexForm form, uint max_count);
    bool SetConfig(ComplexForm form);
    bool SetConfig(const yutovo_calculator::Unit& unit);

    ResultType GetResultType();

    void GetCastUnits(std::vector<yutovo_calculator::Unit>& cast_units);

    virtual std::string ToHtml() const;

public:
    Config::AutoResultConfig config;
};

typedef std::shared_ptr<AutoResult> AutoResultPtr;

}

#endif
