/*
 * Yutovo Editor
 * Copyright (C) 2022-2026 Yutovo developers. All rights reserved.
 * This file is a part of the Yutovo project
 * SPDX-License-Identifier: GPL-3.0-only
 */

#include "style.h"
#include "document.h"
#include <algorithm>
#include <boost/lexical_cast.hpp>
#ifdef min
#undef min
#endif
#include <boost/uuid/uuid_generators.hpp>
#include <boost/uuid/uuid_io.hpp>
#include "rapidjson/writer.h"

#ifdef _MSC_VER
#undef GetObject
#endif

namespace yutovo
{

//StringFormat

StringFormat::StringFormat(const boost::uuids::uuid _id, const std::string _family, uint _size, bool _bold, bool _italic, bool _underline, 
    bool _strikethrough, bool _subscript, bool _superscript, Color _text_color, Color _text_bg_color, Color _text_bg_selection_color) :
    id(_id),
    family(_family), 
    size(_size),
    bold(_bold),
    italic(_italic),
    underline(_underline),
    strikethrough(_strikethrough),
    subscript(_subscript),
    superscript(_superscript),
    text_color(_text_color),
    text_bg_color(_text_bg_color),
    text_bg_selection_color(_text_bg_selection_color)
{
}

StringFormat::StringFormat(const std::string _family, uint _size, bool _bold, bool _italic, bool _underline, bool _strikethrough, bool _subscript, 
    bool _superscript, Color _text_color, Color _text_bg_color, Color _text_bg_selection_color) :
    StringFormat(boost::uuids::random_generator()(), _family, _size, _bold, _italic, _underline, _strikethrough, _subscript, _superscript, 
    _text_color, _text_bg_color, _text_bg_selection_color)
{
}

bool StringFormat::operator==(const StringFormat& f) const
{
    return family == f.family && size == f.size && bold == f.bold && italic == f.italic && underline == f.underline && 
        strikethrough == f.strikethrough && subscript == f.subscript && superscript == f.superscript && text_color == f.text_color && 
        text_bg_color == f.text_bg_color && text_bg_selection_color == f.text_bg_selection_color;
}

bool StringFormat::operator!=(const StringFormat& f) const
{
    return !operator==(f);
}

void StringFormat::ToJson(rapidjson::Value& value, rapidjson::Document::AllocatorType& alloc)
{
    rapidjson::Value obj(rapidjson::kObjectType);
    rapidjson::Value _uuid(boost::uuids::to_string(id).c_str(), alloc);
    obj.AddMember("id", _uuid, alloc);
    rapidjson::Value _family(family.c_str(), alloc);
    obj.AddMember("family", _family, alloc);
    obj.AddMember("size", size, alloc);
    obj.AddMember("bold", bold, alloc);
    obj.AddMember("italic", italic, alloc);
    obj.AddMember("underline", underline, alloc);
    obj.AddMember("strikethrough", strikethrough, alloc);
    obj.AddMember("subscript", subscript, alloc);
    obj.AddMember("superscript", superscript, alloc);
    obj.AddMember("text_color", text_color.ToInt(), alloc);
    obj.AddMember("text_bg_color", text_bg_color.ToInt(), alloc);
    obj.AddMember("text_bg_selection_color", text_bg_selection_color.ToInt(), alloc);
    value.PushBack(obj, alloc);
}

bool StringFormat::FromJson(const rapidjson::Value::ConstObject& value, rapidjson::Document::AllocatorType& alloc)
{
    if (!value.HasMember("id") || !value["id"].IsString())
        return false;
    auto id_str = value["id"].GetString();
    try
    {
        id = boost::lexical_cast<boost::uuids::uuid>(id_str);
    }
    catch (std::bad_cast& ex)
    {
        return false;
    }

    if (!value.HasMember("family") || !value["family"].IsString())
        return false;
    family = value["family"].GetString();

    if (!value.HasMember("size"))
        return false;
    if (value["size"].IsFloat())
        size = (int)value["size"].GetFloat();
    else if (value["size"].IsInt())
        size = value["size"].GetInt();
    else
        return false;

    if (value.HasMember("bold") && value["bold"].IsBool())
        bold = value["bold"].GetBool();

    if (value.HasMember("italic") && value["italic"].IsBool())
        italic = value["italic"].GetBool();

    if (value.HasMember("underline") && value["underline"].IsBool())
        underline = value["underline"].GetBool();

    if (value.HasMember("strikethrough") && value["strikethrough"].IsBool())
        strikethrough = value["strikethrough"].GetBool();

    if (value.HasMember("subscript") && value["subscript"].IsBool())
        subscript = value["subscript"].GetBool();
    
    if (value.HasMember("superscript") && value["superscript"].IsBool())
        superscript = value["superscript"].GetBool();

    if (!value.HasMember("text_color") || !value["text_color"].IsUint())
        text_color = Color::Black();
    else
        text_color = Color::FromInt(value["text_color"].GetUint());

    if (!value.HasMember("text_bg_color") || !value["text_bg_color"].IsUint())
        text_bg_color = Color::White();
    else
        text_bg_color = Color::FromInt(value["text_bg_color"].GetUint());

    if (!value.HasMember("text_bg_selection_color") || !value["text_bg_selection_color"].IsUint())
        text_bg_selection_color = Color::Blue();
    else
        text_bg_selection_color = Color::FromInt(value["text_bg_selection_color"].GetUint());

    return true;
}

std::string StringFormat::ToString()
{
    rapidjson::Document json;
    json.SetObject();
    rapidjson::Value string_format(rapidjson::kArrayType);
    auto& alloc = json.GetAllocator();
    ToJson(string_format, alloc);
    json.AddMember("string_format", string_format, alloc);
    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    json.Accept(writer);
    return buffer.GetString();
}

void StringFormat::Reset()
{
    family = "";
    size = 0;
    bold = false;
    italic = false;
    underline = false;
    strikethrough = false;
}

//StringFormats

StringFormatPtr StringFormats::GetFormat(const std::string _family, uint _size, bool _bold, bool _italic, bool _underline, bool _strikethrough, 
    bool _subscript, bool _superscript, Color _text_color, Color _text_bg_color, Color _text_bg_selection_color)
{
    StringFormatPtr format(new StringFormat(_family, _size, _bold, _italic, _underline, _strikethrough, _subscript, _superscript, _text_color, _text_bg_color, 
        _text_bg_selection_color));
    //return the present format
    for (StringFormatPtr& f : string_formats)
    {
        if (*f == *format)
            return f;
    }

    //or create a new one
    string_formats.push_back(format);
    return format;
}

StringFormatPtr StringFormats::GetFormat(const StringFormat& source)
{
    //return the present format
    for (StringFormatPtr& f : string_formats)
    {
        if (*f == source)
            return f;
    }

    //or create a new one
    StringFormatPtr f(new StringFormat(source.family, source.size, source.bold, source.italic, source.underline, source.strikethrough, source.subscript, 
        source.superscript, Color::Black(), Color::White(), Color::Blue()));
    string_formats.push_back(f);
    return f;
}

StringFormatPtr StringFormats::GetFormat(const StringFormatPtr& source, const float scale)
{
    return GetFormat(source->family, std::round(source->size * scale), source->bold, source->italic, source->underline, source->strikethrough, 
        source->subscript, source->superscript, source->text_color, source->text_bg_color, source->text_bg_selection_color);
}

StringFormatPtr StringFormats::GetFormat(const boost::uuids::uuid& _id)
{
    auto it = std::find_if(string_formats.begin(), string_formats.end(), 
        [_id](auto& f)
        {
            return f->id == _id;
        });
    if (it != string_formats.end())
        return *it;
    return nullptr;
}

void StringFormats::AddFormats(const StringFormats& source)
{
    for (auto& f : source.string_formats)
    {
        auto it = std::find_if(string_formats.begin(), string_formats.end(), 
            [f](const StringFormatPtr format)
            {
                return format->id == f->id;
            });
        if (it == string_formats.end())
            string_formats.push_back(f);
    }
}

void StringFormats::ToJson(rapidjson::Value& value, rapidjson::Document::AllocatorType& alloc)
{
    for (auto& f : string_formats)
        f->ToJson(value, alloc);
}

void StringFormats::ToJson(rapidjson::Value& value, rapidjson::Document::AllocatorType& alloc, const std::vector<ElementPtr>& elements)
{
    std::function<void(const std::vector<ElementPtr>&)> add_format =
        [&](const std::vector<ElementPtr>& elements)
        {
            for (auto& el : elements)
            {
                if (el->type == ElementType::STRING || el->type == ElementType::CODE_STRING)
                    el->GetStringFormat()->ToJson(value, alloc);
                else
                    add_format(el->elements->elements);
            }
        };

    add_format(elements);
}

void StringFormats::ToJson(rapidjson::Value& value, rapidjson::Document::AllocatorType& alloc, const std::set<StringFormatPtr>& used)
{
    for (auto& f : string_formats)
    {
        if (used.find(f) != used.end())
            f->ToJson(value, alloc);
    }
}

bool StringFormats::FromJson(const rapidjson::Value::ConstArray& arr, rapidjson::Document::AllocatorType& alloc)
{
    std::vector<StringFormatPtr> _string_formats;
    for (rapidjson::SizeType i = 0; i < arr.Size(); ++i)
    {
        if (!arr[i].IsObject())
            return false;
        rapidjson::Value::ConstObject value = arr[i].GetObject();
        StringFormatPtr s(new StringFormat());
        if (!s->FromJson(value, alloc))
            return false;
        auto it = std::find_if(_string_formats.begin(), _string_formats.end(), 
            [s](auto& f)
            {
                return f->id == s->id;
            });
        if (it == _string_formats.end())
            _string_formats.push_back(s);
    }
    for (auto& f : _string_formats)
    {
        auto it = std::find_if(string_formats.begin(), string_formats.end(), 
            [f](auto& s)
            {
                return f->id == s->id;
            });
        if (it == string_formats.end())
            string_formats.push_back(f);
    }
    return true;
}

//ParagraphFormat

ParagraphFormat::ParagraphFormat(std::string _name, Alignment _alignment, WordWrap _word_wrap, uint _line_spacing, uint _indent_before, uint _indent_after,
    uint _indent_first_line, uint _spacing_before, uint _spacing_after, StringFormatPtr _string_format, const std::u32string& _marker) :
    name(_name),
    alignment(_alignment),
    word_wrap(_word_wrap),
    line_spacing(_line_spacing),
    indent_before(_indent_before),
    indent_after(_indent_after),
    indent_first_line(_indent_first_line),
    spacing_before(_spacing_before),
    spacing_after(_spacing_after),
    default_string_format(_string_format),
    marker(_marker)
{
}

bool ParagraphFormat::operator==(const ParagraphFormat& f) const
{
    return name == f.name && alignment == f.alignment && word_wrap == f.word_wrap && line_spacing == f.line_spacing && indent_before == f.indent_before &&
        indent_after == f.indent_after && indent_first_line == f.indent_first_line && spacing_before == f.spacing_before && spacing_after == f.spacing_after &&
        *default_string_format == *f.default_string_format && marker == f.marker;
}

void ParagraphFormat::ToJson(rapidjson::Value& value, rapidjson::Document::AllocatorType& alloc)
{
    rapidjson::Value obj(rapidjson::kObjectType);
    rapidjson::Value _name(name.c_str(), alloc);
    obj.AddMember("name", _name, alloc);
    obj.AddMember("alignment", (int)alignment, alloc);
    obj.AddMember("word_wrap", (int)word_wrap, alloc);
    obj.AddMember("line_spacing", line_spacing, alloc);
    obj.AddMember("indent_before", indent_before, alloc);
    obj.AddMember("indent_after", indent_after, alloc);
    obj.AddMember("indent_first_line", indent_first_line, alloc);
    obj.AddMember("spacing_before", spacing_before, alloc);
    obj.AddMember("spacing_after", spacing_after, alloc);
    rapidjson::Value _uuid(boost::uuids::to_string(default_string_format->id).c_str(), alloc);
    obj.AddMember("default_string_format", _uuid, alloc);
    if (!marker.empty())
    {
        rapidjson::Value _marker(ToBasicString(marker).c_str(), alloc);
        obj.AddMember("marker", _marker, alloc);
    }
    value.PushBack(obj, alloc);
}

bool ParagraphFormat::FromJson(Document* document, const rapidjson::Value::ConstObject& value, rapidjson::Document::AllocatorType& alloc)
{
    if (!value.HasMember("default_string_format") || !value["default_string_format"].IsString())
        return false;
    
    auto id_str = value["default_string_format"].GetString();
    try
    {
        auto id = boost::lexical_cast<boost::uuids::uuid>(id_str);
        default_string_format = document->GetStringFormat(id);
    }
    catch (std::bad_cast& ex)
    {
        return false;
    }

    if (!default_string_format)
        default_string_format = document->GetStringFormat("Arial", 14, false, false, false, false, false, false, Color::Black(), 
            Color::White(), Color::Blue());

    if (!value.HasMember("name") || !value["name"].IsString())
        return false;
    name = value["name"].GetString();

    if (!value.HasMember("alignment") || !value["alignment"].IsInt() || value["alignment"].GetInt() < 0 || value["alignment"].GetInt() > (int)Alignment::Justify)
        return false;
    alignment = (Alignment)value["alignment"].GetInt();

    if (!value.HasMember("word_wrap") || !value["word_wrap"].IsInt() || value["word_wrap"].GetInt() < 0 || value["word_wrap"].GetInt() > (int)WordWrap::Normal)
        return false;
    word_wrap = (WordWrap)value["word_wrap"].GetInt();

    if (!value.HasMember("line_spacing") || !value["line_spacing"].IsInt() || value["line_spacing"].GetInt() < 0 || value["line_spacing"].GetInt() > 1000)
        return false;
    line_spacing = value["line_spacing"].GetInt();

    if (!value.HasMember("indent_before") || !value["indent_before"].IsInt() || value["indent_before"].GetInt() < 0 || value["indent_before"].GetInt() > 10000)
        return false;
    indent_before = value["indent_before"].GetInt();

    if (!value.HasMember("indent_after") || !value["indent_after"].IsInt() || value["indent_after"].GetInt() < 0 || value["indent_after"].GetInt() > 10000)
        return false;
    indent_after = value["indent_after"].GetInt();

    if (!value.HasMember("indent_first_line") || !value["indent_first_line"].IsInt() || value["indent_first_line"].GetInt() < 0 || value["indent_first_line"].GetInt() > 10000)
        return false;
    indent_first_line = value["indent_first_line"].GetInt();

    if (!value.HasMember("spacing_before") || !value["spacing_before"].IsInt() || value["spacing_before"].GetInt() < 0 || value["spacing_before"].GetInt() > 10000)
        return false;
    spacing_before = value["spacing_before"].GetInt();

    if (!value.HasMember("spacing_after") || !value["spacing_after"].IsInt() || value["spacing_after"].GetInt() < 0 || value["spacing_after"].GetInt() > 10000)
        return false;
    spacing_after = value["spacing_after"].GetInt();

    if (value.HasMember("marker") && value["marker"].IsString())
        marker = ToUtfString(value["marker"].GetString());

    return true;
}

bool ParagraphFormat::IsListMarker(const std::u32string& marker)
{
    return marker == small_circle_marker || marker == large_circle_marker || marker == diamond_marker || marker == square_marker ||
        IsNumberedMarker(marker);
}

bool ParagraphFormat::IsNumberedMarker(const std::u32string& marker)
{
    return marker == numbered_dot_marker || marker == numbered_bracket_marker;
}

std::u32string ParagraphFormat::NumberedText(uint number, const std::u32string& marker)
{
    std::u32string text = ToUtfString(std::to_string(number));
    if (marker == numbered_bracket_marker)
        return text + U")";
    return text + U".";
}

int ParagraphFormat::HeadingLevel(const std::string& name)
{
    static const std::map<std::string, int> headings =
        {
            {"Header 1", 1}, {"Header 2", 2}, {"Header 3", 3}, {"Header 4", 4},
            {"Заголовок 1", 1}, {"Заголовок 2", 2}, {"Заголовок 3", 3}, {"Заголовок 4", 4},
            {"Encabezado 1", 1}, {"Encabezado 2", 2}, {"Encabezado 3", 3}, {"Encabezado 4", 4},
            {"Cabeçalho 1", 1}, {"Cabeçalho 2", 2}, {"Cabeçalho 3", 3}, {"Cabeçalho 4", 4},
            {"Überschrift 1", 1}, {"Überschrift 2", 2}, {"Überschrift 3", 3}, {"Überschrift 4", 4},
            {"Titre 1", 1}, {"Titre 2", 2}, {"Titre 3", 3}, {"Titre 4", 4},
            {"Titolo 1", 1}, {"Titolo 2", 2}, {"Titolo 3", 3}, {"Titolo 4", 4}
        };

    auto it = headings.find(name);
    if (it == headings.end())
        return 0;
    return it->second;
}

std::string ParagraphFormat::ToString()
{
    rapidjson::Document json;
    json.SetObject();
    rapidjson::Value string_format(rapidjson::kArrayType);
    auto& alloc = json.GetAllocator();
    ToJson(string_format, alloc);
    json.AddMember("string_format", string_format, alloc);
    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    json.Accept(writer);
    return buffer.GetString();
}

//ParagraphFormats

ParagraphFormats::ParagraphFormats(StringFormatsPtr _string_formats, const yutovo_calculator::Language language) :
    string_formats(_string_formats)
{
    //there are predefined paragraph styles
    GetFormat("Text body", ParagraphFormat::Alignment::Left, ParagraphFormat::WordWrap::Normal, 5, 10, 10, 0, 10, 10, 
        string_formats->GetFormat("Arial", 14, false, false, false, false, false, false, Color::Black(), Color::White(), Color::Blue()), U"", language);
    GetFormat("Header 1", ParagraphFormat::Alignment::Left, ParagraphFormat::WordWrap::Normal, 5, 10, 10, 0, 10, 10, 
        string_formats->GetFormat("Arial", 30, true, false, false, false, false, false, Color::Black(), Color::White(), Color::Blue()), U"", language);
    GetFormat("Header 2", ParagraphFormat::Alignment::Left, ParagraphFormat::WordWrap::Normal, 5, 10, 10, 0, 10, 10, 
        string_formats->GetFormat("Arial", 26, true, false, false, false, false, false, Color::Black(), Color::White(), Color::Blue()), U"", language);
    GetFormat("Header 3", ParagraphFormat::Alignment::Left, ParagraphFormat::WordWrap::Normal, 5, 10, 10, 0, 10, 10,
        string_formats->GetFormat("Arial", 22, true, false, false, false, false, false, Color::Black(), Color::White(), Color::Blue()), U"", language);
    GetFormat("Header 4", ParagraphFormat::Alignment::Left, ParagraphFormat::WordWrap::Normal, 5, 10, 10, 0, 10, 10,
        string_formats->GetFormat("Arial", 16, true, false, false, false, false, false, Color::Black(), Color::White(), Color::Blue()), U"", language);
    GetFormat("Example", ParagraphFormat::Alignment::Left, ParagraphFormat::WordWrap::Normal, 5, 10, 10, 0, 10, 10,
        string_formats->GetFormat("Arial", 14, false, true, false, false, false, false, Color::Black(), Color::White(), Color::Blue()), U"", language);
    GetFormat("Monospace", ParagraphFormat::Alignment::Left, ParagraphFormat::WordWrap::Normal, 5, 10, 10, 0, 10, 10, 
        string_formats->GetFormat("Courier New", 12, false, false, false, false, false, false, Color::Black(), Color::White(), Color::Blue()), U"", language);
    GetFormat("Code", ParagraphFormat::Alignment::Left, ParagraphFormat::WordWrap::None, 2, 2, 2, 0, 2, 2, 
        string_formats->GetFormat("FreeMono", 14, false, false, false, false, false, false, Color::Black(), Color::White(), Color::Blue()), U"", language);
}

ParagraphFormatPtr ParagraphFormats::GetFormat(std::string _name, ParagraphFormat::Alignment _alignment, ParagraphFormat::WordWrap _word_wrap,
    uint _line_spacing, uint _indent_before, uint _indent_after, uint _indent_first_line, uint _spacing_before, uint _spacing_after,
    StringFormatPtr _string_format, const std::u32string& _marker, const yutovo_calculator::Language language)
{
    //return the present format
    for (auto& p : paragraph_formats)
    {
        if (p->name == _name && p->alignment == _alignment && p->word_wrap == _word_wrap && p->line_spacing == _line_spacing &&
            p->indent_before == _indent_before && p->indent_after == _indent_after && p->indent_first_line == _indent_first_line &&
            p->spacing_before == _spacing_before && p->spacing_after == _spacing_after && *p->default_string_format == *_string_format &&
            p->marker == _marker)
            return p;
    }

    //or create a new one
    ParagraphFormatPtr p(new ParagraphFormat(TranslateName(_name, language), _alignment, _word_wrap, _line_spacing, _indent_before,
        _indent_after, _indent_first_line, _spacing_before, _spacing_after, _string_format, _marker));
    paragraph_formats.push_back(p);
    return p;
}

ParagraphFormatPtr ParagraphFormats::GetFormat(const std::string& name, const yutovo_calculator::Language language)
{
    const auto tr_name = TranslateName(name, language);
    auto it = std::find_if(paragraph_formats.begin(), paragraph_formats.end(), 
        [&tr_name](auto& p)
        {
            return p->name == tr_name;
        });
    if (it == paragraph_formats.end())
        return nullptr;
    return *it;
}

void ParagraphFormats::GetFormats(std::vector<ParagraphFormatPtr>& formats)
{
    formats = paragraph_formats;
}

void ParagraphFormats::ToJson(rapidjson::Value& value, rapidjson::Document::AllocatorType& alloc)
{
    for (auto& f : paragraph_formats)
        f->ToJson(value, alloc);
}

bool ParagraphFormats::FromJson(Document* document, const rapidjson::Value::ConstArray& arr, rapidjson::Document::AllocatorType& alloc)
{
    std::vector<ParagraphFormatPtr> _paragraph_formats;
    for (rapidjson::SizeType i = 0; i < arr.Size(); ++i)
    {
        if (!arr[i].IsObject())
            return false;
        ParagraphFormatPtr p(new ParagraphFormat());
        if (!p->FromJson(document, arr[i].GetObject(), alloc))
            return false;
        auto it = std::find_if(_paragraph_formats.begin(), _paragraph_formats.end(), 
            [p](auto& f)
            {
                return *f == *p;
            });
        if (it == _paragraph_formats.end())
            _paragraph_formats.push_back(p);
    }
    paragraph_formats = _paragraph_formats;
    for (auto& p : paragraph_formats)
        p->name = TranslateName(p->name, document->config.language);
    return true;
}

std::string ParagraphFormats::TranslateName(const std::string& name, const yutovo_calculator::Language language)
{
    static std::map<std::string, std::string> ru_tr = 
        {
            {"Text body", "Основной текст"},
            {"Header 1", "Заголовок 1"},
            {"Header 2", "Заголовок 2"},
            {"Header 3", "Заголовок 3"},
            {"Header 4", "Заголовок 4"},
            {"Example", "Пример"},
            {"Monospace", "Моноширинный"},
            {"Code", "Код"}
        };
    static std::map<std::string, std::string> es_tr = 
        {
            {"Text body", "Cuerpo de texto"},
            {"Header 1", "Encabezado 1"},
            {"Header 2", "Encabezado 2"},
            {"Header 3", "Encabezado 3"},
            {"Header 4", "Encabezado 4"},
            {"Example", "Ejemplo"},
            {"Monospace", "Monoespaciado"},
            {"Code", "Código"}
        };
    static std::map<std::string, std::string> pt_br_tr = 
        {
            {"Text body", "Corpo do texto"},
            {"Header 1", "Cabeçalho 1"},
            {"Header 2", "Cabeçalho 2"},
            {"Header 3", "Cabeçalho 3"},
            {"Header 4", "Cabeçalho 4"},
            {"Example", "Exemplo"},
            {"Monospace", "Monoespaçado"},
            {"Code", "Código"}
        };
    static std::map<std::string, std::string> de_tr =
        {
            {"Text body", "Standardtext"},
            {"Header 1", "Überschrift 1"},
            {"Header 2", "Überschrift 2"},
            {"Header 3", "Überschrift 3"},
            {"Header 4", "Überschrift 4"},
            {"Example", "Beispiel"},
            {"Monospace", "Monospace"},
            {"Code", "Code"}
        };
    static std::map<std::string, std::string> fr_tr =
        {
            {"Text body", "Corps de texte"},
            {"Header 1", "Titre 1"},
            {"Header 2", "Titre 2"},
            {"Header 3", "Titre 3"},
            {"Header 4", "Titre 4"},
            {"Example", "Exemple"},
            {"Monospace", "Monospace"},
            {"Code", "Code"}
        };
    static std::map<std::string, std::string> it_tr =
        {
            {"Text body", "Corpo del testo"},
            {"Header 1", "Titolo 1"},
            {"Header 2", "Titolo 2"},
            {"Header 3", "Titolo 3"},
            {"Header 4", "Titolo 4"},
            {"Example", "Esempio"},
            {"Monospace", "Monospace"},
            {"Code", "Codice"}
        };
    static std::map<std::string, std::string> nl_tr =
        {
            {"Text body", "Standaardtekst"},
            {"Header 1", "Kop 1"},
            {"Header 2", "Kop 2"},
            {"Header 3", "Kop 3"},
            {"Header 4", "Kop 4"},
            {"Example", "Voorbeeld"},
            {"Monospace", "Monospace"},
            {"Code", "Code"}
        };

    switch (language)
    {
    case yutovo_calculator::Language::Russian:
        {
            auto it = ru_tr.find(name);
            if (it != ru_tr.end())
                return it->second;
        }
        break;
    case yutovo_calculator::Language::Spanish:
        {
            auto it = es_tr.find(name);
            if (it != es_tr.end())
                return it->second;
        }
        break;
    case yutovo_calculator::Language::BrazilianPortuguese:
        {
            auto it = pt_br_tr.find(name);
            if (it != pt_br_tr.end())
                return it->second;
        }
        break;
    case yutovo_calculator::Language::German:
        {
            auto it = de_tr.find(name);
            if (it != de_tr.end())
                return it->second;
        }
        break;
    case yutovo_calculator::Language::French:
        {
            auto it = fr_tr.find(name);
            if (it != fr_tr.end())
                return it->second;
        }
        break;
    case yutovo_calculator::Language::Italian:
        {
            auto it = it_tr.find(name);
            if (it != it_tr.end())
                return it->second;
        }
        break;
    case yutovo_calculator::Language::Dutch:
        {
            auto it = nl_tr.find(name);
            if (it != nl_tr.end())
                return it->second;
        }
        break;
    default:
        return name;
    }
    return name;
}

//FormulaFormat

FormulaFormat::FormulaFormat(const std::string& _name, StringFormatPtr _string_format, uint _inter_spacing, 
    int _left_margin, int _top_margin, int _right_margin, int _bottom_margin, Color _color, Color _bg_color, Color _bg_selection_color) : 
    name(_name),
    string_format(_string_format),
    inter_spacing(_inter_spacing),
    left_margin(_left_margin),
    top_margin(_top_margin),
    right_margin(_right_margin),
    bottom_margin(_bottom_margin),
    color(_color),
    bg_color(_bg_color),
    bg_selection_color(_bg_selection_color)
{
}

bool FormulaFormat::operator==(const FormulaFormat& f) const
{
    return name == f.name && *string_format == *f.string_format && inter_spacing == f.inter_spacing &&
        left_margin == f.left_margin &&  top_margin == f.top_margin && right_margin == f.right_margin && bottom_margin == f.bottom_margin &&
        color == f.color && bg_color == f.bg_color && bg_selection_color == f.bg_selection_color;
}

//FormulaFormats

FormulaFormats::FormulaFormats(StringFormatsPtr _string_formats) :
    string_formats(_string_formats)
{
    GetFormat("Code", string_formats->GetFormat("FreeMono", 14, false, false, false, false, false, false, Color::Black(), Color::White(), Color::Blue()), 
        2, 5, 2, 5, 2, Color::Black(), Color::White(), Color::Blue());
    GetFormat("Formula", string_formats->GetFormat("FreeMono", 14, false, false, false, false, false, false, Color::Black(), Color::White(), Color::Blue()), 
        2, 2, 2, 2, 2, Color::Black(), Color::White(), Color::Blue());
    GetFormat("OnlyShapeFormula", string_formats->GetFormat("FreeMono", 14, false, false, false, false, false, false, Color::Black(), Color::White(), Color::Blue()), 
        0, 0, 0, 0, 0, Color{0xff, 0x40, 0x40, 0x40}, Color::White(), Color::Blue());
}

FormulaFormatPtr FormulaFormats::GetFormat(const std::string& name)
{
    for (auto f : formula_formats)
    {
        if (f->name == name)
            return f;
    }
    return nullptr;
}

FormulaFormatPtr FormulaFormats::GetFormat(const std::string& name, StringFormatPtr string_format, uint inter_spacing, 
    int left_margin, int top_margin, int right_margin, int bottom_margin, Color color, Color bg_color, Color bg_selection_color)
{
    FormulaFormatPtr format(new FormulaFormat(name, string_format, inter_spacing, 
        left_margin, top_margin, right_margin, bottom_margin, color, bg_color, bg_selection_color));
    
    //return the present format
    for (auto f : formula_formats)
    {
        if (*f == *format)
            return f;
    }

    //or create a new one
    formula_formats.emplace_back(format);
    return format;
}

//AxisFormat

void AxisFormat::ToJson(rapidjson::Value& value, rapidjson::Document::AllocatorType& alloc)
{
    rapidjson::Value obj(rapidjson::kObjectType);
    obj.AddMember("color", color.ToInt(), alloc);
    obj.AddMember("width", (int)width, alloc);
    obj.AddMember("ticks", ticks, alloc);
    value.AddMember("axis", obj, alloc);
}

bool AxisFormat::FromJson(const rapidjson::Value::ConstObject& value, rapidjson::Document::AllocatorType& alloc)
{
    if (value.HasMember("axis") && value["axis"].IsObject())
    {
        auto r = value["axis"].GetObject();
        if (!r.HasMember("color") || !r["color"].IsUint())
            color = Color::Black();
        else
            color = Color::FromInt(r["color"].GetUint());
        if (!r.HasMember("width") || !r["width"].IsInt() || (int)r["width"].GetInt() < 1 || (int)r["width"].GetInt() > 10)
            width = 1;
        else
            width = (int)r["width"].GetInt();
        if (!r.HasMember("ticks") || !r["ticks"].IsBool())
            ticks = true;
        else
            ticks = r["ticks"].GetBool();
    }
    return true;
}

//GraphFormat

void GraphFormat::ToJson(rapidjson::Value& value, rapidjson::Document::AllocatorType& alloc)
{
    rapidjson::Value obj(rapidjson::kObjectType);
    obj.AddMember("width", (int)size.width, alloc);
    obj.AddMember("height", (int)size.height, alloc);
    obj.AddMember("color", color.ToInt(), alloc);
    obj.AddMember("grid_width", (int)grid_width, alloc);
    axis.ToJson(obj, alloc);
    value.AddMember("graph_format", obj, alloc);
}

bool GraphFormat::FromJson(const rapidjson::Value::ConstObject& value, rapidjson::Document::AllocatorType& alloc)
{
    if (value.HasMember("graph_format") && value["graph_format"].IsObject())
    {
        auto r = value["graph_format"].GetObject();
        if (!r.HasMember("width") || !r["width"].IsInt() || (int)r["width"].GetInt() < 100)
            size.width = 400;
        else
            size.width = (int)r["width"].GetInt();
        if (!r.HasMember("height") || !r["height"].IsInt() || (int)r["height"].GetInt() < 100)
            size.height = 400;
        else
            size.height = (int)r["height"].GetInt();
        if (!r.HasMember("color") || !r["color"].IsUint())
            color = Color::Black();
        else
            color = Color::FromInt(r["color"].GetUint());
        if (!r.HasMember("grid_width") || !r["grid_width"].IsInt() || (int)r["grid_width"].GetInt() > 10)
            grid_width = 1;
        else
            grid_width = (int)r["grid_width"].GetInt();
        axis.FromJson(r, alloc);
    }
    return true;
}

void PlotFormat::ToJson(rapidjson::Value& value, rapidjson::Document::AllocatorType& alloc)
{
    rapidjson::Value obj(rapidjson::kObjectType);
    obj.AddMember("width", (int)width, alloc);
    obj.AddMember("color", color.ToInt(), alloc);
    obj.AddMember("style", (int)style, alloc);
    obj.AddMember("histogram_style", (int)histogram_style, alloc);
    value.AddMember("plot_format", obj, alloc);
}

bool PlotFormat::FromJson(const rapidjson::Value::ConstObject& value, rapidjson::Document::AllocatorType& alloc)
{
    if (value.HasMember("plot_format") && value["plot_format"].IsObject())
    {
        auto r = value["plot_format"].GetObject();
        if (!r.HasMember("width") || !r["width"].IsInt() || (int)r["width"].GetInt() < 1 || (int)r["width"].GetInt() > 10)
            width = 1;
        else
            width = (int)r["width"].GetInt();
        if (!r.HasMember("color") || !r["color"].IsUint())
            color = Color::Black();
        else
            color = Color::FromInt(r["color"].GetUint());
        if (!r.HasMember("style") || !r["style"].IsInt() || (int)r["style"].GetInt() < 0 || (int)r["style"].GetInt() > (int)SurfaceStyle::POINTS)
            style = SurfaceStyle::HEIGHT;
        else
            style = (SurfaceStyle)r["style"].GetInt();
        //interim builds serialized the histogram styles inside "style" starting at 8 - move them to histogram_style
        if (r.HasMember("style") && r["style"].IsInt())
        {
            int v = r["style"].GetInt();
            if (v >= 8 && v <= 8 + (int)HistogramStyle::MARKS)
                histogram_style = (HistogramStyle)(v - 8);
        }
        if (r.HasMember("histogram_style") && r["histogram_style"].IsInt())
        {
            int v = r["histogram_style"].GetInt();
            if (v >= 0 && v <= (int)HistogramStyle::MARKS)
                histogram_style = (HistogramStyle)v;
        }
    }
    return true;
}

//CodeFormat

CodeFormat::CodeFormat(const std::string& _name, uint _left_indent, uint _top_indent, uint _right_indent, uint _bottom_indent, 
    uint _left_margin, uint _top_margin, uint _right_margin, uint _bottom_margin, uint _paragraph_spacing, Color _border_color) :
    name(_name), 
    left_indent(_left_indent),
    top_indent(_top_indent),
    right_indent(_right_indent),
    bottom_indent(_bottom_indent),
    left_margin(_left_margin),
    top_margin(_top_margin),
    right_margin(_right_margin),
    bottom_margin(_bottom_margin), 
    paragraph_spacing(_paragraph_spacing),
    border_color(_border_color)
{
}

bool CodeFormat::operator==(const CodeFormat& c) const
{
    return name == c.name && left_indent == c.left_indent && top_indent == c.top_indent && bottom_indent == c.bottom_indent && 
        paragraph_spacing == c.paragraph_spacing && border_color == c.border_color;
}

//CodeFormats

CodeFormats::CodeFormats()
{
}

CodeFormatPtr CodeFormats::GetFormat(const std::string& name)
{
    for (auto c : code_formats)
    {
        if (c->name == name)
            return c;
    }
    return nullptr;
}

CodeFormatPtr CodeFormats::GetFormat(const std::string& name, uint left_indent, uint top_indent, uint right_indent, uint bottom_indent, 
    uint left_margin, uint top_margin, uint right_margin, uint bottom_margin, uint paragraph_spacing, Color border_color)
{
    CodeFormatPtr format(new CodeFormat(name, left_indent, top_indent, right_indent, bottom_indent, 
        left_margin, top_margin, right_margin, bottom_margin, paragraph_spacing, border_color));
    
    //return the present format
    for (auto c : code_formats)
    {
        if (*c == *format)
            return c;
    }

    //or create a new one
    code_formats.emplace_back(format);
    return format;
}

//TextFormat

bool TextFormat::operator==(const TextFormat& t) const
{
    return paging == t.paging && left_indent == t.left_indent && top_indent == t.top_indent && right_indent == t.right_indent && 
        bottom_indent == t.bottom_indent && paragraph_spacing == t.paragraph_spacing;
}

void TextFormat::ToJson(rapidjson::Value& value, rapidjson::Document::AllocatorType& alloc)
{
    rapidjson::Value obj(rapidjson::kObjectType);
    obj.AddMember("paging", (int)paging, alloc);
    obj.AddMember("left_indent", left_indent, alloc);
    obj.AddMember("top_indent", top_indent, alloc);
    obj.AddMember("right_indent", right_indent, alloc);
    obj.AddMember("bottom_indent", bottom_indent, alloc);
    obj.AddMember("paragraph_spacing", paragraph_spacing, alloc);
    value.AddMember("text_format", obj, alloc);
}

bool TextFormat::FromJson(const rapidjson::Value::ConstObject& value, rapidjson::Document::AllocatorType& alloc)
{
    if (value.HasMember("text_format") && value["text_format"].IsObject())
    {
        auto r = value["text_format"].GetObject();
        if (!r.HasMember("paging") || !r["paging"].IsInt() || (int)r["paging"].GetInt() != 0)
            paging = Paging::WEB_VIEW;
        else
            paging = (Paging)r["paging"].GetInt();
        if (r.HasMember("left_indent") && r["left_indent"].IsInt())
            left_indent = r["left_indent"].GetInt();
        if (r.HasMember("top_indent") && r["top_indent"].IsInt())
            top_indent = r["top_indent"].GetInt();
        if (r.HasMember("right_indent") && r["right_indent"].IsInt())
            right_indent = r["right_indent"].GetInt();
        if (r.HasMember("bottom_indent") && r["bottom_indent"].IsInt())
            bottom_indent = r["bottom_indent"].GetInt();
        if (r.HasMember("paragraph_spacing") && r["paragraph_spacing"].IsInt())
            paragraph_spacing = r["paragraph_spacing"].GetInt();
        if (left_indent < 0 || left_indent > 100)
            left_indent = 10;
        if (top_indent < 0 || top_indent > 100)
            top_indent = 10;
        if (right_indent < 0 || right_indent > 100)
            right_indent = 10;
        if (bottom_indent < 0 || bottom_indent > 100)
            bottom_indent = 10;
        if (paragraph_spacing < 0 || paragraph_spacing > 100)
            paragraph_spacing = 10;
    }
    return true;
}

std::vector<TextFormatPtr> TextFormats::text_formats;

TextFormatPtr TextFormats::GetFormat(TextFormat::Paging paging, uint left_indent, uint top_indent, uint right_indent, uint bottom_indent, uint paragraph_spacing, 
    Size size)
{
    for (auto& t : text_formats)
    {
        if (t->paging == paging && t->left_indent == left_indent && t->top_indent == top_indent && t->right_indent == right_indent && 
            t->bottom_indent == bottom_indent && t->paragraph_spacing == paragraph_spacing && t->size == size)
            return t;
    }

    TextFormatPtr t(new TextFormat{paging, left_indent, top_indent, right_indent, bottom_indent, paragraph_spacing, size});
    text_formats.push_back(t);
    return t;
}

}
