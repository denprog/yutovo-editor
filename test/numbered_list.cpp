/*
 * Yutovo Editor
 * Copyright (C) 2022-2026 Yutovo developers. All rights reserved.
 * This file is a part of the Yutovo project
 * SPDX-License-Identifier: GPL-3.0-only
 */

#include <gtest/gtest.h>
#include "mock.h"
#include "paragraph.h"
#include "style.h"
#include <QFontMetrics>
#include <cmath>
#include <fstream>
#include <map>

namespace yutovo_test
{

using namespace yutovo;
using namespace std::chrono_literals;

//Apply both numbered list variants to a paragraph
TEST_F(NumberedListTest, numbered_list1)
{
    Start(600);

    //the computed number of the item must be drawn
    EXPECT_CALL(window_mock, DrawText).Times(testing::AnyNumber());
    EXPECT_CALL(window_mock, DrawText("1.", testing::_, testing::_, testing::_, testing::_, testing::_)).Times(testing::AtLeast(1));

    document.InsertString("Item", true);
    document.WaitTask(document.SetCurrentParagraphMarker(ParagraphFormat::numbered_dot_marker, true));
    auto paragraph = (Paragraph*)document.GetElement(ElementId{0, 0}).get();
    ASSERT_TRUE(paragraph->marker == ParagraphFormat::numbered_dot_marker) << ToBasicString(paragraph->marker);
    ASSERT_TRUE(paragraph->marker_format->text_color == Color::Black()) << paragraph->marker_format->text_color.ToHex();
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<ol>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">Item</span>"
                "</li>"
            "</ol>"
        "</body>") 
        << document.ToHtml();
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState(0, 0, 0, 4)) << document.GetEditorState().ToString();

    //switching the variant replaces the marker - the drawn number changes its punctuation
    EXPECT_CALL(window_mock, DrawText("1)", testing::_, testing::_, testing::_, testing::_, testing::_)).Times(testing::AtLeast(1));
    document.WaitTask(document.SetCurrentParagraphMarker(ParagraphFormat::numbered_bracket_marker, true));
    paragraph = (Paragraph*)document.GetElement(ElementId{0, 0}).get();
    ASSERT_TRUE(paragraph->marker == ParagraphFormat::numbered_bracket_marker) << ToBasicString(paragraph->marker);
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<ol>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">Item</span>"
                "</li>"
            "</ol>"
        "</body>") 
        << document.ToHtml();
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState(0, 0, 0, 4)) << document.GetEditorState().ToString();

    document.WaitTask(document.SetCurrentParagraphMarker(ParagraphFormat::numbered_dot_marker, true));
    paragraph = (Paragraph*)document.GetElement(ElementId{0, 0}).get();
    ASSERT_TRUE(paragraph->marker == ParagraphFormat::numbered_dot_marker) << ToBasicString(paragraph->marker);
    ASSERT_TRUE(document.ToHtml().find("<li>") != std::string::npos) << document.ToHtml();
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState(0, 0, 0, 4)) << document.GetEditorState().ToString();

    //the number is drawn by a separate redraw task - give it time before the mock expectation is verified
    std::this_thread::sleep_for(200ms);
}

//Applying the same variant again toggles the marker off
TEST_F(NumberedListTest, numbered_list2)
{
    Start(600);

    document.InsertString("Item", true);
    document.WaitTask(document.SetCurrentParagraphMarker(ParagraphFormat::numbered_dot_marker, true));
    document.WaitTask(document.SetCurrentParagraphMarker(ParagraphFormat::numbered_dot_marker, true)); //toggle off
    auto paragraph = (Paragraph*)document.GetElement(ElementId{0, 0}).get();
    ASSERT_TRUE(paragraph->marker.empty()) << ToBasicString(paragraph->marker);
    ASSERT_TRUE(!paragraph->marker_format) << "the marker format must be cleared together with the marker";
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<p>"
                "<span style=\"font-family:'Arial';font-size:14px;\">Item</span>"
            "</p>"
        "</body>") 
        << document.ToHtml();
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState(0, 0, 0, 4)) << document.GetEditorState().ToString();

    document.Undo();
    document.WaitUndo();
    paragraph = (Paragraph*)document.GetElement(ElementId{0, 0}).get();
    ASSERT_TRUE(paragraph->marker == ParagraphFormat::numbered_dot_marker) << ToBasicString(paragraph->marker);
    ASSERT_TRUE(paragraph->marker_format->text_color == Color::Black()) << "undo must restore the marker format";
    ASSERT_TRUE(document.ToHtml().find("<li>") != std::string::npos) << document.ToHtml();
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState(0, 0, 0, 4)) << document.GetEditorState().ToString();

    document.Redo();
    document.WaitRedo();
    paragraph = (Paragraph*)document.GetElement(ElementId{0, 0}).get();
    ASSERT_TRUE(paragraph->marker.empty()) << ToBasicString(paragraph->marker);
    ASSERT_TRUE(document.ToHtml().find("<li>") == std::string::npos) << document.ToHtml();
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState(0, 0, 0, 4)) << document.GetEditorState().ToString();
}

//Enter in the middle of a numbered item splits it - both parts keep the marker and the numbers follow
TEST_F(NumberedListTest, numbered_list3)
{
    Start(600);

    document.InsertString("First", true);
    document.WaitTask(document.SetCurrentParagraphMarker(ParagraphFormat::numbered_dot_marker, true));
    document.MoveCaretLeft(false);
    document.WaitTask(document.MoveCaretLeft(false));
    document.WaitTask(document.InsertParagraph(true));
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<ol>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">Fir</span>"
                "</li>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">st</span>"
                "</li>"
            "</ol>"
        "</body>") 
        << document.ToHtml();
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState(1, 0, 0, 0)) << document.GetEditorState().ToString();

    document.Undo();
    document.WaitUndo();
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<ol>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">First</span>"
                "</li>"
            "</ol>"
        "</body>") 
        << document.ToHtml();
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState(0, 0, 0, 3)) << document.GetEditorState().ToString();

    document.Redo();
    document.WaitRedo();
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState(1, 0, 0, 0)) << document.GetEditorState().ToString();
}

//Enter at the end of a numbered item continues the list - the numbers are computed per item
TEST_F(NumberedListTest, numbered_list4)
{
    Start(600);

    //allow the plain text draws - with a specific expectation present every other DrawText call would fail as unexpected
    EXPECT_CALL(window_mock, DrawText).Times(testing::AnyNumber());
    //the computed numbers of the items must be drawn
    EXPECT_CALL(window_mock, DrawText("1.", testing::_, testing::_, testing::_, testing::_, testing::_)).Times(testing::AtLeast(1));
    EXPECT_CALL(window_mock, DrawText("2.", testing::_, testing::_, testing::_, testing::_, testing::_)).Times(testing::AtLeast(1));

    document.InsertString("First", true);
    document.WaitTask(document.SetCurrentParagraphMarker(ParagraphFormat::numbered_dot_marker, true));
    document.WaitTask(document.InsertParagraph(true));
    auto paragraph = (Paragraph*)document.GetElement(ElementId{0, 0}).get();
    ASSERT_TRUE(paragraph->marker == ParagraphFormat::numbered_dot_marker) << ToBasicString(paragraph->marker);
    paragraph = (Paragraph*)document.GetElement(ElementId{0, 1}).get();
    ASSERT_TRUE(paragraph->marker == ParagraphFormat::numbered_dot_marker) << ToBasicString(paragraph->marker);
    ASSERT_TRUE(paragraph->marker_format->text_color == Color::Black()) << "the new paragraph inherits the marker format";
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<ol>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">First</span>"
                "</li>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\"></span>"
                "</li>"
            "</ol>"
        "</body>") 
        << document.ToHtml();
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState(1, 0, 0, 0)) << document.GetEditorState().ToString();

    document.WaitTask(document.InsertString("Second", true));
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<ol>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">First</span>"
                "</li>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">Second</span>"
                "</li>"
            "</ol>"
        "</body>") 
        << document.ToHtml();
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState(1, 0, 0, 6)) << document.GetEditorState().ToString();

    //undo of the typed text and of the list-continuing Enter - two steps return the single item
    document.Undo();
    document.WaitUndo();
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<ol>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">First</span>"
                "</li>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\"></span>"
                "</li>"
            "</ol>"
        "</body>") 
        << document.ToHtml();
    document.Undo();
    document.WaitUndo();
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<ol>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">First</span>"
                "</li>"
            "</ol>"
        "</body>") 
        << document.ToHtml();
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState(0, 0, 0, 5)) << document.GetEditorState().ToString();

    document.Redo();
    document.WaitRedo();
    document.Redo();
    document.WaitRedo();
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<ol>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">First</span>"
                "</li>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">Second</span>"
                "</li>"
            "</ol>"
        "</body>") 
        << document.ToHtml();
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState(1, 0, 0, 6)) << document.GetEditorState().ToString();

    //the marker is drawn by a separate redraw task - give it time before the mock expectation is verified
    std::this_thread::sleep_for(200ms);
}

//Enter on an empty numbered item exits the list instead of adding a new paragraph
TEST_F(NumberedListTest, numbered_list5)
{
    Start(600);

    document.InsertString("One", true);
    document.WaitTask(document.InsertParagraph(true));
    document.WaitTask(document.SetCurrentParagraphMarker(ParagraphFormat::numbered_bracket_marker, true));
    ASSERT_TRUE(document.ToHtml().find("<li>") != std::string::npos) << document.ToHtml();

    document.WaitTask(document.InsertParagraph(true)); //exits the list
    auto paragraph = (Paragraph*)document.GetElement(ElementId{0, 1}).get();
    ASSERT_TRUE(paragraph->marker.empty()) << ToBasicString(paragraph->marker);
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<p>"
                "<span style=\"font-family:'Arial';font-size:14px;\">One</span>"
            "</p>"
            "<p>"
                "<span style=\"font-family:'Arial';font-size:14px;\"></span>"
            "</p>"
        "</body>") 
        << document.ToHtml();
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState(1, 0, 0, 0)) << document.GetEditorState().ToString();

    document.Undo();
    document.WaitUndo();
    paragraph = (Paragraph*)document.GetElement(ElementId{0, 1}).get();
    ASSERT_TRUE(paragraph->marker == ParagraphFormat::numbered_bracket_marker) << ToBasicString(paragraph->marker);
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<p>"
                "<span style=\"font-family:'Arial';font-size:14px;\">One</span>"
            "</p>"
            "<ol>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\"></span>"
                "</li>"
            "</ol>"
        "</body>") 
        << document.ToHtml();
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState(1, 0, 0, 0)) << document.GetEditorState().ToString();

    document.Redo();
    document.WaitRedo();
    paragraph = (Paragraph*)document.GetElement(ElementId{0, 1}).get();
    ASSERT_TRUE(paragraph->marker.empty()) << ToBasicString(paragraph->marker);
    ASSERT_TRUE(document.ToHtml().find("<li>") == std::string::npos) << document.ToHtml();
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState(1, 0, 0, 0)) << document.GetEditorState().ToString();
}

//Applying a variant to a selection marks all the selected paragraphs, applying it again clears them
TEST_F(NumberedListTest, numbered_list6)
{
    Start(600);

    document.InsertString("One text", true);
    document.InsertParagraph(true);
    document.InsertString("Two", true);
    document.InsertParagraph(true);
    document.WaitTask(document.InsertString("Three", true));
    document.MoveCaretUp(false);
    document.MoveCaretEnd(false);
    document.WaitTask(document.MoveCaretUp(true)); //select from the middle of the first paragraph through the whole second one

    document.WaitTask(document.SetCurrentParagraphMarker(ParagraphFormat::numbered_dot_marker, true));
    ASSERT_TRUE(((Paragraph*)document.GetElement(ElementId{0, 0}).get())->marker == ParagraphFormat::numbered_dot_marker) << 
        "the first paragraph must be marked";
    ASSERT_TRUE(((Paragraph*)document.GetElement(ElementId{0, 1}).get())->marker == ParagraphFormat::numbered_dot_marker) << 
        "the second paragraph must be marked";
    ASSERT_TRUE(((Paragraph*)document.GetElement(ElementId{0, 2}).get())->marker.empty()) << "the third paragraph must stay plain";
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<ol>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">One text</span>"
                "</li>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">Two</span>"
                "</li>"
            "</ol>"
            "<p>"
                "<span style=\"font-family:'Arial';font-size:14px;\">Three</span>"
            "</p>"
        "</body>") 
        << document.ToHtml();

    //all the selected paragraphs carry the marker - applying it again clears them
    document.WaitTask(document.SetCurrentParagraphMarker(ParagraphFormat::numbered_dot_marker, true));
    ASSERT_TRUE(((Paragraph*)document.GetElement(ElementId{0, 0}).get())->marker.empty());
    ASSERT_TRUE(((Paragraph*)document.GetElement(ElementId{0, 1}).get())->marker.empty());
    ASSERT_TRUE(((Paragraph*)document.GetElement(ElementId{0, 2}).get())->marker.empty());
    ASSERT_TRUE(document.ToHtml().find("<li>") == std::string::npos) << document.ToHtml();

    document.Undo();
    document.WaitUndo();
    ASSERT_TRUE(((Paragraph*)document.GetElement(ElementId{0, 0}).get())->marker == ParagraphFormat::numbered_dot_marker);
    ASSERT_TRUE(((Paragraph*)document.GetElement(ElementId{0, 1}).get())->marker == ParagraphFormat::numbered_dot_marker);
    ASSERT_TRUE(document.ToHtml().find("<li>") != std::string::npos) << document.ToHtml();

    document.Redo();
    document.WaitRedo();
    ASSERT_TRUE(((Paragraph*)document.GetElement(ElementId{0, 0}).get())->marker.empty());
    ASSERT_TRUE(((Paragraph*)document.GetElement(ElementId{0, 1}).get())->marker.empty());
    ASSERT_TRUE(document.ToHtml().find("<li>") == std::string::npos) << document.ToHtml();

    //a selection spanning list and plain paragraphs marks them all - they form one numbered run
    //the redo leaves the caret somewhere in the first two paragraphs - two downs reach the end of the last one from either
    document.MoveCaretEnd(false);
    document.WaitTask(document.MoveCaretDown(false));
    document.WaitTask(document.MoveCaretDown(false));
    document.WaitTask(document.MoveCaretUp(true));
    document.WaitTask(document.MoveCaretUp(true)); //select from the end of the first paragraph through the whole third one
    document.WaitTask(document.SetCurrentParagraphMarker(ParagraphFormat::numbered_bracket_marker, true));
    ASSERT_TRUE(((Paragraph*)document.GetElement(ElementId{0, 0}).get())->marker == ParagraphFormat::numbered_bracket_marker);
    ASSERT_TRUE(((Paragraph*)document.GetElement(ElementId{0, 1}).get())->marker == ParagraphFormat::numbered_bracket_marker);
    ASSERT_TRUE(((Paragraph*)document.GetElement(ElementId{0, 2}).get())->marker == ParagraphFormat::numbered_bracket_marker);
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<ol>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">One text</span>"
                "</li>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">Two</span>"
                "</li>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">Three</span>"
                "</li>"
            "</ol>"
        "</body>") 
        << document.ToHtml();

    document.Undo();
    document.WaitUndo();
    ASSERT_TRUE(document.ToHtml().find("<li>") == std::string::npos) << document.ToHtml();
}

//Backspace at the beginning of a numbered item removes the marker first, the second backspace joins the paragraphs
TEST_F(NumberedListTest, numbered_list7)
{
    Start(600);

    document.InsertString("One", true);
    document.WaitTask(document.InsertParagraph(true));
    document.WaitTask(document.InsertString("Two", true));
    document.WaitTask(document.SetCurrentParagraphMarker(ParagraphFormat::numbered_dot_marker, true));
    document.WaitTask(document.MoveCaretHome(false));

    document.WaitTask(document.DeleteElements(true, true)); //backspace removes the marker
    auto paragraph = (Paragraph*)document.GetElement(ElementId{0, 1}).get();
    ASSERT_TRUE(paragraph->marker.empty()) << ToBasicString(paragraph->marker);
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<p>"
                "<span style=\"font-family:'Arial';font-size:14px;\">One</span>"
            "</p>"
            "<p>"
                "<span style=\"font-family:'Arial';font-size:14px;\">Two</span>"
            "</p>"
        "</body>") 
        << document.ToHtml();
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState(1, 0, 0, 0)) << document.GetEditorState().ToString();

    document.Undo();
    document.WaitUndo();
    paragraph = (Paragraph*)document.GetElement(ElementId{0, 1}).get();
    ASSERT_TRUE(paragraph->marker == ParagraphFormat::numbered_dot_marker) << ToBasicString(paragraph->marker);
    ASSERT_TRUE(document.ToHtml().find("<li>") != std::string::npos) << document.ToHtml();
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState(1, 0, 0, 0)) << document.GetEditorState().ToString();

    document.Redo();
    document.WaitRedo();
    paragraph = (Paragraph*)document.GetElement(ElementId{0, 1}).get();
    ASSERT_TRUE(paragraph->marker.empty()) << ToBasicString(paragraph->marker);

    document.WaitTask(document.DeleteElements(true, true)); //the second backspace joins the paragraphs
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<p>"
                "<span style=\"font-family:'Arial';font-size:14px;\">OneTwo</span>"
            "</p>"
        "</body>") 
        << document.ToHtml();
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState(0, 0, 0, 3)) << document.GetEditorState().ToString();
}

//The numbered marker survives save/load together with its format
TEST_F(NumberedListTest, numbered_list8)
{
    Start(600);

    document.InsertString("First", true);
    document.WaitTask(document.SetCurrentParagraphMarker(ParagraphFormat::numbered_dot_marker, true));
    document.InsertParagraph(true);
    document.WaitTask(document.InsertString("Second", true));
    std::string html = document.ToHtml();
    auto format_id = ((Paragraph*)document.GetElement(ElementId{0, 0}).get())->marker_format->id;
    ASSERT_TRUE(html.find("<li>") != std::string::npos) << html;

    document.WaitTask(document.Save("numbered_list8.yut"));
    std::this_thread::sleep_for(200ms);
    document.Load("numbered_list8.yut");
    document.WaitLoad();
    std::this_thread::sleep_for(200ms);

    ASSERT_TRUE(document.ToHtml() == html) << document.ToHtml();
    auto paragraph = (Paragraph*)document.GetElement(ElementId{0, 0}).get();
    ASSERT_TRUE(paragraph->marker == ParagraphFormat::numbered_dot_marker) << ToBasicString(paragraph->marker);
    ASSERT_TRUE(paragraph->marker_format) << "the marker format must be restored by its saved id";
    ASSERT_TRUE(paragraph->marker_format->id == format_id) << "the marker format must keep its serialization id";
    ASSERT_TRUE(paragraph->marker_format->text_color == Color::Black());
    paragraph = (Paragraph*)document.GetElement(ElementId{0, 1}).get();
    ASSERT_TRUE(paragraph->marker == ParagraphFormat::numbered_dot_marker) << ToBasicString(paragraph->marker);
    ASSERT_TRUE(paragraph->marker_format) << "the marker format must be restored by its saved id";
}

//Pasting text into a numbered item does not disturb the marker
TEST_F(NumberedListTest, numbered_list9)
{
    Start(600);

    EXPECT_CALL(window_mock, OnCopyResult).WillRepeatedly(
        [&](CopyResult result)
        {
            ASSERT_TRUE(result == CopyResult::Success);
        });

    EXPECT_CALL(window_mock, OnPasteResult).WillRepeatedly(
        [&](PasteResult result)
        {
            ASSERT_TRUE(result == PasteResult::Success);
        });

    document.InsertString("Item", true);
    document.WaitTask(document.SetCurrentParagraphMarker(ParagraphFormat::numbered_bracket_marker, true));
    document.MoveCaretHome(true);
    document.WaitTask(document.Copy(clipboard_json, clipboard_text));
    document.MoveCaretEnd(false);
    document.WaitTask(document.Paste(clipboard_json));
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<ol>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">ItemItem</span>"
                "</li>"
            "</ol>"
        "</body>") 
        << document.ToHtml();
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState(0, 0, 0, 8)) << document.GetEditorState().ToString();
    ASSERT_TRUE(document.ToText() == U"ItemItem") << ToBasicString(document.ToText());

    document.Undo();
    document.WaitUndo();
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<ol>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">Item</span>"
                "</li>"
            "</ol>"
        "</body>") 
        << document.ToHtml();
    ASSERT_TRUE(((Paragraph*)document.GetElement(ElementId{0, 0}).get())->marker == ParagraphFormat::numbered_bracket_marker) << 
        "undo of the paste must keep the marker";

    document.Redo();
    document.WaitRedo();
    ASSERT_TRUE(document.ToText() == U"ItemItem") << ToBasicString(document.ToText());
}

//ToText does not contain the numbers
TEST_F(NumberedListTest, numbered_list10)
{
    Start(600);

    document.InsertString("One", true);
    document.SetCurrentParagraphMarker(ParagraphFormat::numbered_bracket_marker, true);
    document.InsertParagraph(true);
    document.WaitTask(document.InsertString("Two", true));
    ASSERT_TRUE(document.ToText() == U"One\nTwo") << ToBasicString(document.ToText());
    ASSERT_TRUE(document.ToHtml().find("1.") == std::string::npos) << 
        "the html must not contain literal numbers - the browser numbers the ol list itself" << document.ToHtml();
}

//The number sits at the text indent of a plain paragraph - the text follows the number
TEST_F(NumberedListTest, numbered_list11)
{
    Start(600);

    document.WaitTask(document.InsertString("Item", true));
    auto paragraph = (Paragraph*)document.GetElement(ElementId{0, 0}).get();
    int left = paragraph->elements->Get(0)->rect.left; //the text position of a plain paragraph
    Rect rect = paragraph->GetAbsoluteRect();

    //allow the plain text draws - with a specific expectation present every other DrawText call would fail as unexpected
    EXPECT_CALL(window_mock, DrawText).Times(testing::AnyNumber());
    //a single item shares the gutter with itself - its number starts exactly at the plain text position
    EXPECT_CALL(window_mock, DrawText("1.", testing::_,
        testing::Field(&Rect::left, rect.left + left), testing::_, testing::_, testing::_)).Times(testing::AtLeast(1));

    document.WaitTask(document.SetCurrentParagraphMarker(ParagraphFormat::numbered_dot_marker, true));
    //the marker is drawn by a separate redraw task - give it time before the mock expectation is verified
    std::this_thread::sleep_for(200ms);
    paragraph = (Paragraph*)document.GetElement(ElementId{0, 0}).get();
    ASSERT_TRUE(paragraph->elements->Get(0)->rect.left > left) << "the text must follow the number";
}

//The number format follows the paragraph format
TEST_F(NumberedListTest, numbered_list12)
{
    Start(600);

    document.InsertString("Head", true);
    document.WaitTask(document.SetCurrentParagraphFormat("Header 1"));
    document.WaitTask(document.SetCurrentParagraphMarker(ParagraphFormat::numbered_bracket_marker, true));
    auto paragraph = (Paragraph*)document.GetElement(ElementId{0, 0}).get();
    ASSERT_TRUE(paragraph->marker == ParagraphFormat::numbered_bracket_marker) << ToBasicString(paragraph->marker);
    ASSERT_TRUE(paragraph->marker_format->size == 30) << "the number must follow the paragraph font size";
    ASSERT_TRUE(paragraph->marker_format->bold) << "the number must follow the paragraph font style";
    ASSERT_TRUE(paragraph->marker_format->text_color == Color::Black());
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<ol>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:30px;\"><strong>Head</strong></span>"
                "</li>"
            "</ol>"
        "</body>") 
        << document.ToHtml();
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState(0, 0, 0, 4)) << document.GetEditorState().ToString();

    document.Undo();
    document.WaitUndo();
    paragraph = (Paragraph*)document.GetElement(ElementId{0, 0}).get();
    ASSERT_TRUE(paragraph->marker.empty()) << ToBasicString(paragraph->marker);
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<h1>"
                "<span style=\"font-family:'Arial';font-size:30px;\"><strong>Head</strong></span>"
            "</h1>"
        "</body>") 
        << document.ToHtml();

    document.Redo();
    document.WaitRedo();
    ASSERT_TRUE(document.ToHtml().find("<li>") != std::string::npos) << document.ToHtml();
    ASSERT_TRUE(((Paragraph*)document.GetElement(ElementId{0, 0}).get())->marker_format->size == 30) << "redo must restore the marker format";
}

//Changing the alignment of a numbered item keeps the marker - the marker is a part of the paragraph format
TEST_F(NumberedListTest, numbered_list13)
{
    Start(600);

    document.InsertString("Item", true);
    document.WaitTask(document.SetCurrentParagraphMarker(ParagraphFormat::numbered_dot_marker, true));
    document.WaitTask(document.ChangeParagraphFormat(ParagraphFormat::Alignment::Center, true));
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<ol>"
                "<li align=\"center\">"
                    "<span style=\"font-family:'Arial';font-size:14px;\">Item</span>"
                "</li>"
            "</ol>"
        "</body>") 
        << document.ToHtml();
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState(0, 0, 0, 4)) << document.GetEditorState().ToString();

    document.Undo();
    document.WaitUndo();
    ASSERT_TRUE(document.ToHtml().find("align=\"center\"") == std::string::npos) << document.ToHtml();
    ASSERT_TRUE(document.ToHtml().find("<li>") != std::string::npos) << document.ToHtml();

    document.Redo();
    document.WaitRedo();
    ASSERT_TRUE(document.ToHtml().find("align=\"center\"") != std::string::npos) << document.ToHtml();
    ASSERT_TRUE(document.ToHtml().find("</li>") != std::string::npos) << document.ToHtml();
}

//A plain paragraph between two numbered runs restarts the numbering
TEST_F(NumberedListTest, numbered_list14)
{
    Start(600);

    document.InsertString("One", true);
    document.WaitTask(document.SetCurrentParagraphMarker(ParagraphFormat::numbered_dot_marker, true));
    document.InsertParagraph(true);
    document.WaitTask(document.InsertString("Two", true));
    document.WaitTask(document.InsertParagraph(true)); //an empty item continues the list
    document.WaitTask(document.InsertParagraph(true)); //enter on the empty item exits the list - a plain paragraph
    document.WaitTask(document.InsertString("Plain", true));
    document.WaitTask(document.InsertParagraph(true)); //the plain paragraph continues
    document.WaitTask(document.InsertString("Three", true));
    document.WaitTask(document.SetCurrentParagraphMarker(ParagraphFormat::numbered_dot_marker, true));
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<ol>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">One</span>"
                "</li>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">Two</span>"
                "</li>"
            "</ol>"
            "<p>"
                "<span style=\"font-family:'Arial';font-size:14px;\">Plain</span>"
            "</p>"
            "<ol>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">Three</span>"
                "</li>"
            "</ol>"
        "</body>") 
        << document.ToHtml();

    document.Undo();
    document.WaitUndo();
    ASSERT_TRUE(((Paragraph*)document.GetElement(ElementId{0, 3}).get())->marker.empty()) << "undo removes the marker of the second run again";
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<ol>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">One</span>"
                "</li>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">Two</span>"
                "</li>"
            "</ol>"
            "<p>"
                "<span style=\"font-family:'Arial';font-size:14px;\">Plain</span>"
            "</p>"
            "<p>"
                "<span style=\"font-family:'Arial';font-size:14px;\">Three</span>"
            "</p>"
        "</body>") 
        << document.ToHtml();

    document.Redo();
    document.WaitRedo();
}

//Changing the variant in the middle of a list closes the ol and starts a new one - the numbering restarts
TEST_F(NumberedListTest, numbered_list15)
{
    Start(600);

    document.InsertString("One", true);
    document.WaitTask(document.SetCurrentParagraphMarker(ParagraphFormat::numbered_dot_marker, true));
    document.InsertParagraph(true);
    document.WaitTask(document.InsertString("Two", true));
    document.WaitTask(document.SetCurrentParagraphMarker(ParagraphFormat::numbered_bracket_marker, true)); //the second item switches the variant
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<ol>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">One</span>"
                "</li>"
            "</ol>"
            "<ol>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">Two</span>"
                "</li>"
            "</ol>"
        "</body>") 
        << document.ToHtml();

    document.Undo();
    document.WaitUndo();
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<ol>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">One</span>"
                "</li>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">Two</span>"
                "</li>"
            "</ol>"
        "</body>") 
        << document.ToHtml();

    document.Redo();
    document.WaitRedo();
}

//A bullet list followed by a numbered one produces a ul and an ol
TEST_F(NumberedListTest, numbered_list16)
{
    Start(600);

    document.InsertString("One", true);
    document.WaitTask(document.SetCurrentParagraphMarker(ParagraphFormat::small_circle_marker, true));
    document.InsertParagraph(true);
    document.WaitTask(document.InsertString("Two", true)); //Enter continues the bullet list
    document.InsertParagraph(true);
    document.WaitTask(document.InsertString("Three", true));
    document.WaitTask(document.SetCurrentParagraphMarker(ParagraphFormat::numbered_bracket_marker, true)); //the third item becomes numbered

    //a bullet paragraph has no number of its own
    ASSERT_TRUE(!ParagraphFormat::IsNumberedMarker(((Paragraph*)document.GetElement(ElementId{0, 0}).get())->marker)) << "a bullet has no number";
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<ul>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">One</span>"
                "</li>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">Two</span>"
                "</li>"
            "</ul>"
            "<ol>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">Three</span>"
                "</li>"
            "</ol>"
        "</body>") 
        << document.ToHtml();

    //the opposite direction - a numbered item becoming a bullet closes the ol and joins the ul run
    document.WaitTask(document.SetCurrentParagraphMarker(ParagraphFormat::small_circle_marker, true));
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<ul>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">One</span>"
                "</li>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">Two</span>"
                "</li>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">Three</span>"
                "</li>"
            "</ul>"
        "</body>") 
        << document.ToHtml();

    document.Undo();
    document.WaitUndo();
    ASSERT_TRUE(document.ToHtml().find("</ol>") != std::string::npos) << document.ToHtml();
    ASSERT_TRUE(((Paragraph*)document.GetElement(ElementId{0, 2}).get())->marker == ParagraphFormat::numbered_bracket_marker);
}

//Removing the marker of a middle item breaks the run - the numbering after it restarts, undo restores it
TEST_F(NumberedListTest, numbered_list17)
{
    Start(600);

    document.InsertString("One", true);
    document.WaitTask(document.SetCurrentParagraphMarker(ParagraphFormat::numbered_dot_marker, true));
    document.InsertParagraph(true);
    document.WaitTask(document.InsertString("Two", true));
    document.InsertParagraph(true);
    document.WaitTask(document.InsertString("Three", true));

    document.WaitTask(document.MoveCaretUp(false));
    document.WaitTask(document.MoveCaretHome(false));
    document.WaitTask(document.DeleteElements(true, true)); //backspace removes the marker of the middle item
    ASSERT_TRUE(((Paragraph*)document.GetElement(ElementId{0, 1}).get())->marker.empty()) << ToBasicString(((Paragraph*)document.GetElement(ElementId{0, 1}).get())->marker);
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<ol>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">One</span>"
                "</li>"
            "</ol>"
            "<p>"
                "<span style=\"font-family:'Arial';font-size:14px;\">Two</span>"
            "</p>"
            "<ol>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">Three</span>"
                "</li>"
            "</ol>"
        "</body>") 
        << document.ToHtml();

    document.Undo();
    document.WaitUndo();
    ASSERT_TRUE(((Paragraph*)document.GetElement(ElementId{0, 1}).get())->marker == ParagraphFormat::numbered_dot_marker) << ToBasicString(((Paragraph*)document.GetElement(ElementId{0, 1}).get())->marker);
}

//The numbers of one run share the width of the widest one - the texts start in a column and the numbers are right-aligned
TEST_F(NumberedListTest, numbered_list18)
{
    Start(600);

    //collect the drawn number rects - the last redraw wins
    std::map<std::string, Rect> number_rects;
    EXPECT_CALL(window_mock, DrawText).Times(testing::AnyNumber()).WillRepeatedly(
        [&](const std::string& text, const StringFormatPtr format, const Rect& rect, const Color color, const Color bg_color, const bool transparent)
        {
            bool digits = text.size() > 1 && (text.back() == '.' || text.back() == ')');
            for (size_t i = 0; digits && i + 1 < text.size(); ++i)
                digits = text[i] >= '0' && text[i] <= '9';
            if (digits)
                number_rects[text] = rect;
        });

    document.InsertString("Item1", true);
    document.WaitTask(document.SetCurrentParagraphMarker(ParagraphFormat::numbered_dot_marker, true));
    for (int i = 2; i <= 12; ++i)
    {
        document.InsertParagraph(true);
        document.WaitTask(document.InsertString("Item" + std::to_string(i), true));
    }
    //the marker is drawn by a separate redraw task - give it time before the rects are checked
    std::this_thread::sleep_for(200ms);

    auto first = (Paragraph*)document.GetElement(ElementId{0, 0}).get();
    auto last = (Paragraph*)document.GetElement(ElementId{0, 11}).get();
    ASSERT_TRUE(first->elements->Get(0)->rect.left == last->elements->Get(0)->rect.left) << "the item texts must start in a column";

    //the numbers are right-aligned in the shared gutter
    int right = number_rects.at("12.").left + number_rects.at("12.").width;
    ASSERT_TRUE(number_rects.at("1.").left + number_rects.at("1.").width == right) << "the number 1. must be right-aligned like 12.";
    ASSERT_TRUE(number_rects.at("9.").left + number_rects.at("9.").width == right) << "the number 9. must be right-aligned like 12.";
    ASSERT_TRUE(number_rects.at("1.").left > first->elements->Get(0)->rect.left - number_rects.at("1.").width) << "sanity - the numbers live left of the text";
}

//Forward delete at the end of an item merges the next paragraph into it - the merged text keeps the item number
TEST_F(NumberedListTest, numbered_list19)
{
    Start(600);

    document.InsertString("One", true);
    document.WaitTask(document.SetCurrentParagraphMarker(ParagraphFormat::numbered_dot_marker, true));
    document.InsertParagraph(true);
    document.WaitTask(document.InsertString("Two", true));
    document.WaitTask(document.MoveCaretUp(false)); //the caret is at the end of the first item
    document.WaitTask(document.MoveCaretEnd(false));

    document.WaitTask(document.DeleteElements(false, true)); //forward delete merges the second item into the first
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<ol>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">OneTwo</span>"
                "</li>"
            "</ol>"
        "</body>") 
        << document.ToHtml();
    //the caret stays at the join point - the place of the deleted paragraph break
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState(0, 0, 0, 3)) << document.GetEditorState().ToString();

    document.Undo();
    document.WaitUndo();
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<ol>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">One</span>"
                "</li>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">Two</span>"
                "</li>"
            "</ol>"
        "</body>") 
        << document.ToHtml();

    document.Redo();
    document.WaitRedo();
    ASSERT_TRUE(document.ToText() == U"OneTwo") << ToBasicString(document.ToText());

    //a plain paragraph below the list merges into the last item the same way
    //the redo leaves the caret at the join point - move it to the end of the merged text first
    document.WaitTask(document.MoveCaretEnd(false));
    document.WaitTask(document.InsertParagraph(true)); //an empty item continues the list
    document.WaitTask(document.InsertParagraph(true)); //enter on the empty item exits the list
    document.WaitTask(document.InsertString("Tail", true));
    document.WaitTask(document.MoveCaretUp(false)); //the caret is at the end of the merged item again
    document.WaitTask(document.MoveCaretEnd(false));
    document.WaitTask(document.DeleteElements(false, true));
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<ol>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">OneTwoTail</span>"
                "</li>"
            "</ol>"
        "</body>") 
        << document.ToHtml();

    document.Undo();
    document.WaitUndo();
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<ol>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">OneTwo</span>"
                "</li>"
            "</ol>"
            "<p>"
                "<span style=\"font-family:'Arial';font-size:14px;\">Tail</span>"
            "</p>"
        "</body>") 
        << document.ToHtml();
}

//Deleting a selected whole middle item renumbers the following items
TEST_F(NumberedListTest, numbered_list20)
{
    Start(600);

    document.InsertString("One", true);
    document.WaitTask(document.SetCurrentParagraphMarker(ParagraphFormat::numbered_dot_marker, true));
    document.InsertParagraph(true);
    document.WaitTask(document.InsertString("Two", true));
    document.InsertParagraph(true);
    document.WaitTask(document.InsertString("Three", true));
    document.WaitTask(document.MoveCaretHome(false)); //the start of the third item
    document.WaitTask(document.MoveCaretUp(false)); //the start of the second item
    document.WaitTask(document.MoveCaretDown(true)); //select the whole second item up to the start of the third one
    document.WaitTask(document.DeleteElements(true, true));
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<ol>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">One</span>"
                "</li>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">Three</span>"
                "</li>"
            "</ol>"
        "</body>") 
        << document.ToHtml();

    document.Undo();
    document.WaitUndo();
    ASSERT_TRUE(document.ToText() == U"One\nTwo\nThree") << ToBasicString(document.ToText());

    document.Redo();
    document.WaitRedo();
    ASSERT_TRUE(document.ToText() == U"One\nThree") << ToBasicString(document.ToText());
}

//Changing the paragraph format by name (the format combobox) drops the marker - the numbered list behaves like the bulleted one
TEST_F(NumberedListTest, numbered_list21)
{
    Start(600);

    document.InsertString("Head", true);
    document.WaitTask(document.SetCurrentParagraphMarker(ParagraphFormat::small_circle_marker, true));
    ASSERT_TRUE(document.ToHtml().find("<ul>") != std::string::npos) << document.ToHtml();

    //the base Header 1 format carries no marker - applying it by name exits the list
    document.WaitTask(document.SetCurrentParagraphFormat("Header 1"));
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<h1>"
                "<span style=\"font-family:'Arial';font-size:30px;\"><strong>Head</strong></span>"
            "</h1>"
        "</body>") 
        << document.ToHtml();

    document.Undo();
    document.WaitUndo();
    ASSERT_TRUE(document.ToHtml().find("<ul><li>") != std::string::npos) << document.ToHtml();

    document.Redo();
    document.WaitRedo();
    ASSERT_TRUE(document.ToHtml().find("<h1>") != std::string::npos) << document.ToHtml();

    //the numbered variant behaves the same
    document.Undo();
    document.WaitUndo();
    document.Undo();
    document.WaitUndo();
    document.WaitTask(document.SetCurrentParagraphMarker(ParagraphFormat::numbered_dot_marker, true));
    ASSERT_TRUE(document.ToHtml().find("<ol><li>") != std::string::npos) << document.ToHtml();
    document.WaitTask(document.SetCurrentParagraphFormat("Header 1"));
    ASSERT_TRUE(document.ToHtml().find("<h1>") != std::string::npos) << document.ToHtml();
    ASSERT_TRUE(document.ToHtml().find("<li>") == std::string::npos) << document.ToHtml();

    document.Undo();
    document.WaitUndo();
    ASSERT_TRUE(document.ToHtml().find("<ol><li>") != std::string::npos) << document.ToHtml();

    document.Redo();
    document.WaitRedo();
    ASSERT_TRUE(document.ToHtml().find("<h1>") != std::string::npos) << document.ToHtml();
}

//Copying whole list items and pasting them keeps the marker of the inserted paragraphs - they join the adjacent run
TEST_F(NumberedListTest, numbered_list22)
{
    Start(600);

    EXPECT_CALL(window_mock, OnCopyResult).WillRepeatedly(
        [&](CopyResult result)
        {
            ASSERT_TRUE(result == CopyResult::Success);
        });

    EXPECT_CALL(window_mock, OnPasteResult).WillRepeatedly(
        [&](PasteResult result)
        {
            ASSERT_TRUE(result == PasteResult::Success);
        });

    document.InsertString("Head", true); //a plain paragraph before the list
    document.InsertParagraph(true);
    document.WaitTask(document.InsertString("One", true));
    document.WaitTask(document.SetCurrentParagraphMarker(ParagraphFormat::numbered_dot_marker, true));
    document.WaitTask(document.SelectAll());
    std::this_thread::sleep_for(200ms);
    document.WaitTask(document.Copy(clipboard_json, clipboard_text));
    std::this_thread::sleep_for(200ms);

    document.WaitTask(document.MoveCaretEnd(false)); //the caret is at the end of the item
    document.WaitTask(document.InsertParagraph(true)); //an empty item continues the list
    document.WaitTask(document.Paste(clipboard_json));
    //every pasted paragraph adopts the format of its copied source - the plain Head stays plain, the item keeps its marker
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<p>"
                "<span style=\"font-family:'Arial';font-size:14px;\">Head</span>"
            "</p>"
            "<ol>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">One</span>"
                "</li>"
            "</ol>"
            "<p>"
                "<span style=\"font-family:'Arial';font-size:14px;\">Head</span>"
            "</p>"
            "<ol>"
                "<li>"
                    "<span style=\"font-family:'Arial';font-size:14px;\">One</span>"
                "</li>"
            "</ol>"
        "</body>") 
        << document.ToHtml();
    ASSERT_TRUE(((Paragraph*)document.GetElement(ElementId{0, 2}).get())->marker.empty()) <<
        "the flattened first paragraph adopts the plain source format";
    auto pasted = (Paragraph*)document.GetElement(ElementId{0, 3}).get();
    ASSERT_TRUE(pasted->marker == ParagraphFormat::numbered_dot_marker) << ToBasicString(pasted->marker);
    ASSERT_TRUE(pasted->marker_format->text_color == Color::Black()) << "the pasted item derives its marker format";

    document.Undo();
    document.WaitUndo();
    std::this_thread::sleep_for(200ms);
    ASSERT_TRUE(document.ToText() == U"Head\nOne\n") << ToBasicString(document.ToText());

    document.Redo();
    document.WaitRedo();
    std::this_thread::sleep_for(200ms);
    ASSERT_TRUE(document.ToText() == U"Head\nOne\nHead\nOne") << ToBasicString(document.ToText());
}

//A document with several numbered runs of both variants survives save/load - the numbering is computed again
TEST_F(NumberedListTest, numbered_list23)
{
    Start(600);

    //the multi-digit numbers of the long runs must be drawn
    EXPECT_CALL(window_mock, DrawText).Times(testing::AnyNumber());
    EXPECT_CALL(window_mock, DrawText("12)", testing::_, testing::_, testing::_, testing::_, testing::_)).Times(testing::AtLeast(1));

    document.InsertString("P1", true);
    document.WaitTask(document.SetCurrentParagraphMarker(ParagraphFormat::numbered_bracket_marker, true));
    for (int i = 2; i <= 12; ++i)
    {
        document.InsertParagraph(true);
        document.WaitTask(document.InsertString("P" + std::to_string(i), true));
    }
    document.WaitTask(document.InsertParagraph(true)); //an empty item continues the list
    document.WaitTask(document.InsertParagraph(true)); //enter on the empty item exits the list
    document.WaitTask(document.InsertString("Plain", true));
    document.InsertParagraph(true);
    document.WaitTask(document.InsertString("D1", true));
    document.WaitTask(document.SetCurrentParagraphMarker(ParagraphFormat::numbered_dot_marker, true));
    document.InsertParagraph(true);
    document.WaitTask(document.InsertString("D2", true));

    std::string html = document.ToHtml();
    int ol_count = 0;
    for (size_t pos = html.find("<ol>"); pos != std::string::npos; pos = html.find("<ol>", pos + 4))
        ++ol_count;
    int li_count = 0;
    for (size_t pos = html.find("<li>"); pos != std::string::npos; pos = html.find("<li>", pos + 4))
        ++li_count;
    ASSERT_TRUE(ol_count == 2) << "two numbered runs must produce two ol lists" << html;
    ASSERT_TRUE(li_count == 14) << html;
    ASSERT_TRUE(html.find("</ol><p>") != std::string::npos) << "the plain paragraph must separate the lists" << html;
    auto last_paren = (Paragraph*)document.GetElement(ElementId{0, 11}).get();

    document.WaitTask(document.Save("numbered_list23.yut"));
    std::this_thread::sleep_for(200ms);
    document.Load("numbered_list23.yut");
    document.WaitLoad();
    std::this_thread::sleep_for(200ms);

    ASSERT_TRUE(document.ToHtml() == html) << document.ToHtml();
    last_paren = (Paragraph*)document.GetElement(ElementId{0, 11}).get();
    ASSERT_TRUE(last_paren->marker == ParagraphFormat::numbered_bracket_marker) << ToBasicString(last_paren->marker);
    ASSERT_TRUE(((Paragraph*)document.GetElement(ElementId{0, 13}).get())->marker == ParagraphFormat::numbered_dot_marker);
}

//The numbered marker is rejected inside a code block - list markers live on plain text paragraphs only
TEST_F(NumberedListTest, numbered_list24)
{
    Start(600);

    document.WaitTask(document.InsertCode(false, true));
    document.WaitTask(document.InsertString("x", true));
    std::string html = document.ToHtml();
    std::u32string text = document.ToText();
    ASSERT_TRUE(document.SetCurrentParagraphMarker(ParagraphFormat::numbered_dot_marker, true) == 0) << "the marker must be rejected without a task";
    ASSERT_TRUE(document.ToHtml() == html) << document.ToHtml();
    ASSERT_TRUE(document.ToText() == text) << ToBasicString(document.ToText());
}

//Caret behavior matches the bulleted list - the number is not a stop, the horizontal and vertical walks stay in the item texts
TEST_F(NumberedListTest, numbered_list25)
{
    Start(600);

    document.InsertString("One", true);
    document.WaitTask(document.SetCurrentParagraphMarker(ParagraphFormat::numbered_dot_marker, true));
    document.InsertParagraph(true);
    document.WaitTask(document.InsertString("Two", true));
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState(1, 0, 0, 3)) << document.GetEditorState().ToString();

    document.WaitTask(document.MoveCaretHome(false));
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState(1, 0, 0, 0)) << document.GetEditorState().ToString();

    //moving left across the paragraph boundary lands at the text end of the item above - there is no stop on the number
    document.WaitTask(document.MoveCaretLeft(false));
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState(0, 0, 0, 3)) << document.GetEditorState().ToString();

    document.WaitTask(document.MoveCaretRight(false));
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState(1, 0, 0, 0)) << document.GetEditorState().ToString();

    document.WaitTask(document.MoveCaretUp(false));
    //the vertical walk keeps the column - from the item start it lands at the text start of the item above
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState(0, 0, 0, 0)) << document.GetEditorState().ToString();
    document.WaitTask(document.MoveCaretDown(false));
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState(1, 0, 0, 0)) << document.GetEditorState().ToString();
    document.WaitTask(document.MoveCaretEnd(false));
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState(1, 0, 0, 3)) << document.GetEditorState().ToString();

    //the word walks stay inside the item text as well
    document.WaitTask(document.MoveCaretWordLeft(false));
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState(1, 0, 0, 0)) << document.GetEditorState().ToString();
    document.WaitTask(document.MoveCaretWordRight(false));
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState(1, 0, 0, 3)) << document.GetEditorState().ToString();
}

//A long item text wraps inside the width reduced by the number gutter - all wrapped rows share the gutter
TEST_F(NumberedListTest, numbered_list26)
{
    Start(600);

    std::u32string long_text = ToUtfString(std::string(20, 'A') + " " + std::string(20, 'B') + " " + std::string(20, 'C') + " " +
        std::string(20, 'D') + " " + std::string(20, 'E'));
    document.WaitTask(document.InsertString(ToBasicString(long_text), true)); //wraps at the default page width
    document.WaitTask(document.SetCurrentParagraphMarker(ParagraphFormat::numbered_dot_marker, true));
    auto paragraph = (Paragraph*)document.GetElement(ElementId{0, 0}).get();
    ASSERT_TRUE(paragraph->elements->Count() > 1) << "the long item text must wrap, rows: " << paragraph->elements->Count();
    int left = paragraph->elements->Get(0)->rect.left;
    for (int i = 1; i < paragraph->elements->Count(); ++i)
        ASSERT_TRUE(paragraph->elements->Get(i)->rect.left == left) << "every wrapped row must start at the same gutter position";
    ASSERT_TRUE(left > 0) << "the rows must be shifted by the number gutter";
    ASSERT_TRUE(document.ToText() == long_text) << ToBasicString(document.ToText());

    document.Undo();
    document.WaitUndo();
    ASSERT_TRUE(document.ToText() == long_text) << ToBasicString(document.ToText());

    document.Redo();
    document.WaitRedo();
    paragraph = (Paragraph*)document.GetElement(ElementId{0, 0}).get();
    ASSERT_TRUE(paragraph->elements->Count() > 1);
}

//The marker shares the text baseline of the first row - a taller element in the row must not center it over the whole row height
TEST_F(NumberedListTest, numbered_list27)
{
    Start(600);

    //real font ascents - the baselines of the row elements must be non-degenerate (the default mock returns 0)
    ON_CALL(window_mock, GetFontAscent).WillByDefault(
        [](const StringFormatPtr format)
        {
            QFont font(format->family.c_str());
            font.setPixelSize(round(format->size / 0.75));
            font.setBold(format->bold);
            font.setItalic(format->italic);
            font.setUnderline(format->underline);
            return QFontMetrics(font).ascent();
        });

    document.InsertString("Item ", true);
    document.WaitTask(document.SetCurrentParagraphMarker(ParagraphFormat::numbered_dot_marker, true));
    //a multi-line text block in the document text joins the string in the same paragraph row and is much taller than the text line
    document.InsertTextBlock(true);
    document.WaitTask(document.InsertString("abc", true));
    document.WaitTask(document.InsertParagraph(true));
    document.WaitTask(document.InsertString("def", true));
    document.WaitTask(document.InsertParagraph(true));
    document.WaitTask(document.InsertString("ghi", true));
    std::this_thread::sleep_for(100ms);

    auto paragraph = (Paragraph*)document.GetElement(ElementId{0, 0}).get();
    Element* row = paragraph->elements->Get(0).get();
    bool has_block = false;
    for (int i = 0; i < row->elements->Count(); ++i)
        has_block |= row->elements->Get(i)->type == ElementType::TEXT_BLOCK;
    ASSERT_TRUE(has_block) << "the text block must stay in the first paragraph row";
    ASSERT_TRUE(paragraph->marker_draw_format != nullptr);
    Size marker_size = window_mock.GetTextSize(U"1.", paragraph->marker_draw_format);
    ASSERT_TRUE(row->rect.height > marker_size.height + 20) << row->rect.height;

    //the number is drawn on the text baseline of the row, not in the middle of the whole row height
    int top = paragraph->GetAbsoluteRect().top + row->rect.top + row->baseline - window_mock.GetFontAscent(paragraph->marker_draw_format);

    //allow the plain text draws - with a specific expectation present every other DrawText call would fail as unexpected
    EXPECT_CALL(window_mock, DrawText).Times(testing::AnyNumber());
    EXPECT_CALL(window_mock, DrawText("1.", testing::_,
        testing::Field(&Rect::top, top), testing::_, testing::_, testing::_)).Times(testing::AtLeast(1));
    document.WaitTask(document.Redraw(ElementId{0}, false));
}

}
