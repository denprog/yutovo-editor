/*
 * Yutovo Editor
 * Copyright (C) 2022-2026 Yutovo developers. All rights reserved.
 * This file is a part of the Yutovo project
 * SPDX-License-Identifier: GPL-3.0-only
 */

#include <gtest/gtest.h>
#include "mock.h"
#include "style.h"

namespace yutovo_test
{

using namespace yutovo;
using namespace std::chrono_literals;

//Insert a vector and undo/redo it
TEST_F(FormulaTest, vector1)
{
    Start(600);

    document.WaitTask(document.InsertVectorElement(true));
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"\
            "<p>"\
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"\
                    "<mrow>"\
                        "<mover accent='true'>"\
                            "<mrow>"\
                                "<mi></mi>"\
                            "</mrow>"\
                            "<mo>⃗</mo>"\
                        "</mover>"\
                    "</mrow>"\
                "</math>"\
            "</p>"\
        "</body>") <<
        document.ToHtml();
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState({0, 0, 0, 0, 0, 0, 0, 1, 0, 0})) << document.GetEditorState().ToString();

    document.Undo();
    document.WaitUndo();
    ASSERT_TRUE(document.ToHtml() == "<body><p><span style=\"font-family:'Arial';font-size:14px;\"></span></p></body>") << document.ToHtml();
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState({0, 0, 0, 0, 0})) << document.GetEditorState().ToString();

    document.Redo();
    document.WaitRedo();
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"\
            "<p>"\
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"\
                    "<mrow>"\
                        "<mover accent='true'>"\
                            "<mrow>"\
                                "<mi></mi>"\
                            "</mrow>"\
                            "<mo>⃗</mo>"\
                        "</mover>"\
                    "</mrow>"\
                "</math>"\
            "</p>"\
        "</body>") <<
        document.ToHtml();
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState({0, 0, 0, 0, 0, 0, 0, 1, 0, 0})) << document.GetEditorState().ToString();
}

//Type inside the vector: the text and the parser string are the row content
TEST_F(FormulaTest, vector2)
{
    Start(600);

    document.WaitTask(document.InsertVectorElement(true));
    document.InsertString(U"a", true);
    document.WaitTask(document.InsertPlus(true));
    document.WaitTask(document.InsertString(U"b", true));
    ASSERT_TRUE(document.ToText() == U"a+b") << ToBasicString(document.ToText());
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"\
            "<p>"\
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"\
                    "<mrow>"\
                        "<mover accent='true'>"\
                            "<mrow>"\
                                "<mi>a</mi>"\
                                "<mo>+</mo>"\
                                "<mi>b</mi>"\
                            "</mrow>"\
                            "<mo>⃗</mo>"\
                        "</mover>"\
                    "</mrow>"\
                "</math>"\
            "</p>"\
        "</body>") <<
        document.ToHtml();
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState({0, 0, 0, 0, 0, 0, 0, 1, 2, 1})) << document.GetEditorState().ToString();

    document.Undo();
    document.WaitUndo();
    std::this_thread::sleep_for(200ms);
    ASSERT_TRUE(document.ToText() == U"a+") << ToBasicString(document.ToText());

    document.Redo();
    document.WaitRedo();
    std::this_thread::sleep_for(200ms);
    ASSERT_TRUE(document.ToText() == U"a+b") << ToBasicString(document.ToText());
}

//The stops left of the row are the arrow and then the whole vector itself; the row is entered from the arrow
TEST_F(FormulaTest, vector3)
{
    Start(600);

    document.WaitTask(document.InsertVectorElement(true));
    document.InsertString(U"a", true);
    document.WaitTask(document.MoveCaretLeft(false)); //before "a", still inside the vector row
    const std::string row_start = document.GetEditorState().ToString();
    //leaving left: the stop left of the row is the arrow - Backspace there dissolves the vector
    document.WaitTask(document.MoveCaretLeft(false));
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,0,0 []") << document.GetEditorState().ToString();
    //from the arrow left leaves through the stop before the whole vector
    document.WaitTask(document.MoveCaretLeft(false));
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,0 []") << document.GetEditorState().ToString();
    //right returns to the arrow, from the arrow right goes straight into the row
    document.WaitTask(document.MoveCaretRight(false));
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,0,0 []") << document.GetEditorState().ToString();
    document.WaitTask(document.MoveCaretRight(false));
    ASSERT_TRUE(document.GetEditorState().ToString() == row_start)
        << document.GetEditorState().ToString() << " != " << row_start;
    //one right from the row end leaves the element into the containing row
    document.WaitTask(document.MoveCaretEnd(false));
    document.WaitTask(document.MoveCaretRight(false));
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,1 []") << document.GetEditorState().ToString();
    //an equation can be appended right away - it swallows the vector into the left part
    document.WaitTask(document.InsertEquation(yutovo_solver::ResultType::AUTO, true));
    ASSERT_TRUE(document.ToText() == U"a=~") << ToBasicString(document.ToText());
    //a single left press from the equation returns to the same position after the vector
    document.WaitTask(document.MoveCaretLeft(false));
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,0,0,1 []") << document.GetEditorState().ToString();
    //entering from the right returns straight into the row end - no stop on the arrow
    //(the vector id got one component longer when the equation swallowed it)
    document.WaitTask(document.MoveCaretLeft(false));
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,0,0,0,1,0,1 []") << document.GetEditorState().ToString();
}

//Selected elements are wrapped into the vector row, the vector takes their place
TEST_F(FormulaTest, vector4)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertString(U"x", true);
    document.WaitTask(document.InsertPlus(true));
    document.WaitTask(document.InsertString(U"1", true));

    //select x+1 and wrap it
    document.WaitTask(document.MoveCaretHome(true));
    document.WaitTask(document.InsertVectorElement(true));
    ASSERT_TRUE(document.ToText() == U"x+1") << ToBasicString(document.ToText());
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"\
            "<p>"\
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"\
                    "<mrow>"\
                        "<mover accent='true'>"\
                            "<mrow>"\
                                "<mi>x</mi>"\
                                "<mo>+</mo>"\
                                "<mi>1</mi>"\
                            "</mrow>"\
                            "<mo>⃗</mo>"\
                        "</mover>"\
                    "</mrow>"\
                "</math>"\
            "</p>"\
        "</body>") <<
        document.ToHtml();
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState({0, 0, 0, 0, 0, 0, 0, 1, 0, 0})) << document.GetEditorState().ToString();

    document.Undo();
    document.WaitUndo();
    std::this_thread::sleep_for(200ms);
    ASSERT_TRUE(document.ToText() == U"x+1") << ToBasicString(document.ToText());
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"\
            "<p>"\
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"\
                    "<mrow>"\
                        "<mi>x</mi>"\
                        "<mo>+</mo>"\
                        "<mi>1</mi>"\
                    "</mrow>"\
                "</math>"\
            "</p>"\
        "</body>") <<
        document.ToHtml();

    document.Redo();
    document.WaitRedo();
    std::this_thread::sleep_for(200ms);
    ASSERT_TRUE(document.ToText() == U"x+1") << ToBasicString(document.ToText());
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"\
            "<p>"\
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"\
                    "<mrow>"\
                        "<mover accent='true'>"\
                            "<mrow>"\
                                "<mi>x</mi>"\
                                "<mo>+</mo>"\
                                "<mi>1</mi>"\
                            "</mrow>"\
                            "<mo>⃗</mo>"\
                        "</mover>"\
                    "</mrow>"\
                "</math>"\
            "</p>"\
        "</body>") <<
        document.ToHtml();

    //the selected row content is cleared back to the placeholder
    document.WaitTask(document.MoveCaretEnd(false));
    document.WaitTask(document.MoveCaretHome(true));
    document.WaitTask(document.DeleteElements(false, true));
    ASSERT_TRUE(document.ToText() == U"") << ToBasicString(document.ToText());
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"\
            "<p>"\
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"\
                    "<mrow>"\
                        "<mover accent='true'>"\
                            "<mrow>"\
                                "<mi></mi>"\
                            "</mrow>"\
                            "<mo>⃗</mo>"\
                        "</mover>"\
                    "</mrow>"\
                "</math>"\
            "</p>"\
        "</body>") <<
        document.ToHtml();

    document.Undo();
    document.WaitUndo();
    std::this_thread::sleep_for(200ms);
    ASSERT_TRUE(document.ToText() == U"x+1") << ToBasicString(document.ToText());
}

//Deleting the vector from the arrow returns the row content into the containing row
TEST_F(FormulaTest, vector5)
{
    Start(600);

    document.WaitTask(document.InsertVectorElement(true));
    document.InsertString(U"a", true);
    document.WaitTask(document.InsertPlus(true));
    document.WaitTask(document.InsertString(U"b", true));
    ASSERT_TRUE(document.ToText() == U"a+b") << ToBasicString(document.ToText());

    //Backspace on the arrow dissolves the vector - the content returns into the containing row
    document.MoveCaretHome(false);
    document.WaitTask(document.MoveCaretLeft(false));
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,0,0 []") << document.GetEditorState().ToString();
    document.WaitTask(document.DeleteElements(true, true));
    ASSERT_TRUE(document.ToText() == U"a+b") << ToBasicString(document.ToText());
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"\
            "<p>"\
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"\
                    "<mrow>"\
                        "<mi>a</mi>"\
                        "<mo>+</mo>"\
                        "<mi>b</mi>"\
                    "</mrow>"\
                "</math>"\
            "</p>"\
        "</body>") <<
        document.ToHtml();

    document.Undo();
    document.WaitUndo();
    std::this_thread::sleep_for(200ms);
    ASSERT_TRUE(document.ToText() == U"a+b") << ToBasicString(document.ToText());
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"\
            "<p>"\
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"\
                    "<mrow>"\
                        "<mover accent='true'>"\
                            "<mrow>"\
                                "<mi>a</mi>"\
                                "<mo>+</mo>"\
                                "<mi>b</mi>"\
                            "</mrow>"\
                            "<mo>⃗</mo>"\
                        "</mover>"\
                    "</mrow>"\
                "</math>"\
            "</p>"\
        "</body>") <<
        document.ToHtml();

    document.Redo();
    document.WaitRedo();
    std::this_thread::sleep_for(200ms);
    ASSERT_TRUE(document.ToText() == U"a+b") << ToBasicString(document.ToText());

    //an empty vector dissolves from the arrow stop left of its content row
    document.WaitTask(document.New());
    document.WaitTask(document.InsertVectorElement(true)); //the caret starts at the empty row start
    document.WaitTask(document.MoveCaretLeft(false)); //the arrow
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,0,0 []") << document.GetEditorState().ToString();
    document.WaitTask(document.DeleteElements(true, true));
    ASSERT_TRUE(document.ToText() == U"") << ToBasicString(document.ToText());
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<p>"
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"
                    "<mrow>"
                        "<mi></mi>"
                    "</mrow>"
                "</math>"
            "</p>"
        "</body>") <<
        document.ToHtml();

    document.Undo();
    document.WaitUndo();
    std::this_thread::sleep_for(200ms);
    //the insert and the delete collapse into one undo step back to the empty document
    ASSERT_TRUE(document.ToText() == U"") << ToBasicString(document.ToText());
    ASSERT_TRUE(document.ToHtml() == "<body><p><span style=\"font-family:'Arial';font-size:14px;\"></span></p></body>") << document.ToHtml();
}

//Copy-paste the vector
TEST_F(FormulaTest, vector6)
{
    Start(600);

    document.WaitTask(document.InsertVectorElement(true));
    document.InsertString(U"a", true);
    document.WaitTask(document.MoveCaretRight(false)); //the stop after the vector
    document.WaitTask(document.MoveCaretLeft(true)); //select the whole vector
    //the lone vector of the block raises the selection to the block level, the caret stays before the vector
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,0 [[{0},0,1]]") << document.GetEditorState().ToString();

    document.WaitTask(document.Copy(clipboard_json, clipboard_text));
    document.WaitTask(document.MoveCaretRight(false));
    document.WaitTask(document.Paste(clipboard_json));
    ASSERT_TRUE(document.ToText() == U"aa") << ToBasicString(document.ToText());
    //the paste after the selected element lands after the code block - the pasted vector opens an own code block
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"\
            "<p>"\
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"\
                    "<mrow>"\
                        "<mover accent='true'>"\
                            "<mrow>"\
                                "<mi>a</mi>"\
                            "</mrow>"\
                            "<mo>⃗</mo>"\
                        "</mover>"\
                    "</mrow>"\
                "</math>"\
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"\
                    "<mrow>"\
                        "<mover accent='true'>"\
                            "<mrow>"\
                                "<mi>a</mi>"\
                            "</mrow>"\
                            "<mo>⃗</mo>"\
                        "</mover>"\
                    "</mrow>"\
                "</math>"\
            "</p>"\
        "</body>") <<
        document.ToHtml();

    document.Undo();
    document.WaitUndo();
    std::this_thread::sleep_for(200ms);
    ASSERT_TRUE(document.ToText() == U"a") << ToBasicString(document.ToText());

    document.Redo();
    document.WaitRedo();
    std::this_thread::sleep_for(200ms);
    ASSERT_TRUE(document.ToText() == U"aa") << ToBasicString(document.ToText());
}

//Save and load a document with the vector
TEST_F(FormulaTest, vector7)
{
    Start(600);

    EXPECT_CALL(window_mock, OnSaveResult).WillOnce([&](const uint task_id, IOResult result, const int document_id)
        {
            ASSERT_TRUE(result == IOResult::Success);
        });

    document.WaitTask(document.InsertVectorElement(true));
    document.InsertString(U"a", true);
    document.WaitTask(document.InsertPlus(true));
    document.WaitTask(document.InsertString(U"b", true));
    document.MoveCaretRight(false); //leave the vector into the containing row
    document.MoveCaretRight(false); //the stop after the vector
    document.InsertString(U"x", true);
    document.WaitTask(document.InsertString(U"y", true));
    ASSERT_TRUE(document.ToText() == U"a+bxy") << ToBasicString(document.ToText());

    document.WaitTask(document.Save("vector1.yut"));
    document.WaitTask(document.New());
    ASSERT_TRUE(document.ToText() == U"") << ToBasicString(document.ToText());

    document.Load("vector1.yut");
    document.WaitLoad();
    std::this_thread::sleep_for(400ms);
    ASSERT_TRUE(document.ToText() == U"a+bxy") << ToBasicString(document.ToText());
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"\
            "<p>"\
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"\
                    "<mrow>"\
                        "<mover accent='true'>"\
                            "<mrow>"\
                                "<mi>a</mi>"\
                                "<mo>+</mo>"\
                                "<mi>b</mi>"\
                            "</mrow>"\
                            "<mo>⃗</mo>"\
                        "</mover>"\
                    "</mrow>"\
                "</math>"\
                "<span style=\"font-family:'FreeMono';font-size:14px;\">xy</span>"\
            "</p>"\
        "</body>") <<
        document.ToHtml();

    //after the load entering from the left stops before the vector, then on the arrow, then enters the row
    document.WaitTask(document.MoveCaretHome(false));
    document.WaitTask(document.MoveCaretRight(false));
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,0 []") << document.GetEditorState().ToString();
    document.WaitTask(document.MoveCaretRight(false));
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,0,0 []") << document.GetEditorState().ToString();
    document.WaitTask(document.MoveCaretRight(false));
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,0,1,0,0 []") << document.GetEditorState().ToString();
}

//The vector is inserted into the document text through an own code block; the row strings are editable
TEST_F(FormulaTest, vector8)
{
    Start(600);

    document.InsertString(U"t", true); //plain text before the code block
    document.WaitTask(document.InsertVectorElement(true));
    ASSERT_TRUE(document.ToText() == U"t") << ToBasicString(document.ToText());
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"\
            "<p>"\
                "<span style=\"font-family:'Arial';font-size:14px;\">t</span>"\
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"\
                    "<mrow>"\
                        "<mover accent='true'>"\
                            "<mrow>"\
                                "<mi></mi>"\
                            "</mrow>"\
                            "<mo>⃗</mo>"\
                        "</mover>"\
                    "</mrow>"\
                "</math>"\
            "</p>"\
        "</body>") <<
        document.ToHtml();
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,1,0,0,0,1,0,0 []") << document.GetEditorState().ToString();

    //collect the vector children ids without descending into strings
    std::vector<ElementId> ids;
    std::function<void(const ElementPtr&)> collect =
        [&](const ElementPtr& el)
        {
            ids.push_back(el->id);
            if (el->type == ElementType::STRING || el->type == ElementType::CODE_STRING || el->type == ElementType::LINK)
                return;
            for (int i = 0; i < el->elements->Count(); ++i)
                collect(el->elements->Get(i));
        };
    collect(document.GetElement(ElementId{0}));

    bool has_row_string = false;
    for (const ElementId& element_id : ids)
    {
        //the arrow shape (child 0) is not a string - the mouse cursor stays an arrow over it
        if (element_id.size() == 8 && element_id[7] == 0)
            ASSERT_FALSE(document.IsString(element_id));
        //the strings inside the row (child 1) are editable
        if (document.IsString(element_id) && document.GetElementType(element_id) == ElementType::CODE_STRING &&
            element_id.size() == 9 && element_id[7] == 1)
        {
            has_row_string = true;
            ASSERT_TRUE(document.IsEditable(element_id)) << document.GetEditorState().ToString();
        }
    }
    ASSERT_TRUE(has_row_string) << "the row strings not found";
}

//A full pass through the vector: entering from the left stops on the arrow first, the row keeps the normal size
TEST_F(FormulaTest, vector9)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertString(U"x", true);
    document.WaitTask(document.InsertPlus(true));
    document.WaitTask(document.InsertVectorElement(true));
    document.InsertString(U"a", true);
    document.WaitTask(document.InsertPlus(true));
    document.WaitTask(document.InsertString(U"b", true));
    ASSERT_TRUE(document.ToText() == U"x+a+b") << ToBasicString(document.ToText());

    //the row content keeps the normal size - the same level as the vector, not a shrunk level + 1
    ElementPtr vector_el = document.FindByType(ElementId{0}, ElementType::VECTOR);
    ASSERT_TRUE(vector_el != nullptr);
    ASSERT_TRUE(vector_el->elements->Get(1)->level == vector_el->level) << "the vector row level is shrunk";

    //walk left out of the vector: the row start is preceded by the arrow, the arrow by the vector itself
    document.WaitTask(document.MoveCaretHome(false)); //the vector row start
    document.WaitTask(document.MoveCaretLeft(false));
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,2,0 []") << document.GetEditorState().ToString(); //the arrow
    document.WaitTask(document.MoveCaretLeft(false));
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,2 []") << document.GetEditorState().ToString(); //the vector itself
    document.WaitTask(document.MoveCaretLeft(false));
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,1 []") << document.GetEditorState().ToString(); //the plus before the vector

    //the full pass right: entering the vector from the left stops before it first
    document.WaitTask(document.MoveCaretRight(false));
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,2 []") << document.GetEditorState().ToString(); //the vector itself

    //then on the arrow, from the arrow into the row, then across the three inner elements a, +, b
    document.WaitTask(document.MoveCaretRight(false));
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,2,0 []") << document.GetEditorState().ToString(); //the arrow
    document.WaitTask(document.MoveCaretRight(false));
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,2,1,0,0 []") << document.GetEditorState().ToString(); //before "a"
    document.WaitTask(document.MoveCaretRight(false));
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,2,1,0,1 []") << document.GetEditorState().ToString(); //after "a"
    document.WaitTask(document.MoveCaretRight(false));
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,2,1,1 []") << document.GetEditorState().ToString(); //the inner plus
    document.WaitTask(document.MoveCaretRight(false));
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,2,1,2,0 []") << document.GetEditorState().ToString(); //before "b"
    document.WaitTask(document.MoveCaretRight(false));
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,2,1,2,1 []") << document.GetEditorState().ToString(); //after "b" - the row end

    //one more right leaves the vector - the last position of the containing row
    document.WaitTask(document.MoveCaretRight(false));
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,3 []") << document.GetEditorState().ToString();
    ASSERT_TRUE(document.ToText() == U"x+a+b") << ToBasicString(document.ToText());
}

//The vector is a notation only - the equation solves the row content
TEST_F(SolverAutoTest, vector1)
{
    Start(600);

    document.InsertCode(false, true);
    document.WaitTask(document.InsertVectorElement(true));
    InsertExpression(U"x+1");
    document.WaitTask(document.MoveCaretRight(false)); //leave the vector into the containing row

    document.WaitTask(document.InsertEquation(yutovo_solver::ResultType::AUTO, true));
    document.WaitSolver();
    std::this_thread::sleep_for(2s);
    ASSERT_TRUE(document.ToText() == U"x+1=1+x") << ToBasicString(document.ToText());
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState({0, 0, 0, 0, 0, 0, 0, 1})) << document.GetEditorState().ToString();
}

//A vector result is shown with the arrow over the column
TEST_F(SolverVectorTest, vector_arrow_result1)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertOpenRoundBracket(true);
    document.InsertString("1", true);
    document.InsertComma(true);
    document.WaitTask(document.InsertString("2", true));
    document.InsertCloseRoundBracket(true);
    document.WaitTask(document.InsertEquation(yutovo_solver::ResultType::VECTOR_REAL, true));
    document.WaitSolver();
    std::this_thread::sleep_for(2s);
    ASSERT_TRUE(document.ToText() == U"(1,2)=((1.),(2.))") << ToBasicString(document.ToText());
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<p>"
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"
                    "<mrow>"
                        "<mrow>"
                            "<mo>(</mo>"
                            "<mi>1</mi>"
                            "<mo>,</mo>"
                            "<mi>2</mi>"
                            "<mo>)</mo>"
                        "</mrow>"
                        "<mo>=</mo>"
                        "<mrow>"
                            "<mrow>"
                                "<mover accent='true'>"
                                    "<mrow>"
                                        "<mo>(</mo>"
                                        "<mtable>"
                                            "<mtr>"
                                                "<mtd><mrow><mi>1.</mi></mrow></mtd>"
                                            "</mtr>"
                                            "<mtr>"
                                                "<mtd><mrow><mi>2.</mi></mrow></mtd>"
                                            "</mtr>"
                                        "</mtable>"
                                        "<mo>)</mo>"
                                        "</mrow>"
                                        "<mo>⃗</mo>"
                                "</mover>"
                            "</mrow>"
                        "</mrow>"
                    "</mrow>"
                "</math>"
            "</p>"
        "</body>")
        << document.ToHtml();
}

//A vector inserted by the button solves through the vector result type
TEST_F(SolverVectorTest, vector_insert1)
{
    Start(600);

    document.InsertCode(false, true);
    document.WaitTask(document.InsertVectorColumn(true, 3));
    document.InsertString("1", true);
    document.MoveCaretRight(false);
    document.InsertString("2", true);
    document.MoveCaretRight(false);
    document.WaitTask(document.InsertString("3", true));
    document.WaitTask(document.MoveCaretRight(false));
    document.WaitTask(document.InsertEquation(yutovo_solver::ResultType::VECTOR_REAL, true));
    document.WaitSolver();
    std::this_thread::sleep_for(2s);
    ASSERT_TRUE(document.ToText() == U"((1),(2),(3))=((1.),(2.),(3.))") << ToBasicString(document.ToText());
}

//Rightward selection over |V|: the caret passes the stop before the vector, the vector is selected as a whole
TEST_F(FormulaTest, vector11)
{
    Start(600);

    document.InsertCode(false, true);
    document.WaitTask(document.InsertModuleBrackets(true));
    document.WaitTask(document.InsertVectorElement(true));
    document.InsertString(U"a", true);

    //the caret on the left module bracket
    for (int i = 0; i < 4; ++i)
        document.WaitTask(document.MoveCaretLeft(false));
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,0 []") << document.GetEditorState().ToString();

    //one shift+right: the bracket is selected, the caret stands before the whole vector
    document.WaitTask(document.MoveCaretRight(true));
    std::cout << "shift+right 0: " << document.GetEditorState().ToString() << std::endl;
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,1 [[{0,0,0,0,0,0},0,1]]") << document.GetEditorState().ToString();

    //the next shift+right selects the vector as one element - not the arrow alone
    document.WaitTask(document.MoveCaretRight(true));
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,2 [[{0,0,0,0,0,0},0,2]]") << document.GetEditorState().ToString();
    ASSERT_TRUE(document.ToText() == U"|a|") << ToBasicString(document.ToText());

    //the selection keeps growing to the whole row
    document.WaitTask(document.MoveCaretRight(true));
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,3 [[{0},0,1]]") << document.GetEditorState().ToString();

    //a plain right press collapses the selection - the row end is the line end, the caret leaves the block
    document.WaitTask(document.MoveCaretRight(false));
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,1 []") << document.GetEditorState().ToString();
}

//Leftward selection from the position after the close bracket: the vector is selected as a whole
TEST_F(FormulaTest, vector12)
{
    Start(600);

    document.InsertCode(false, true);
    document.WaitTask(document.InsertModuleBrackets(true));
    document.WaitTask(document.InsertVectorElement(true));
    document.InsertString(U"a", true);
    //the position after the close bracket - the code row end
    document.WaitTask(document.MoveCaretHome(false)); //the line start - on the code block
    document.WaitTask(document.MoveCaretRight(false)); //enter the code row onto the left bracket
    document.WaitTask(document.MoveCaretEnd(false));
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,3 []") << document.GetEditorState().ToString();
    //one shift+left: the close bracket is selected
    document.WaitTask(document.MoveCaretLeft(true));
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,2 [[{0,0,0,0,0,0},2,1]]") << document.GetEditorState().ToString();
    //the next shift+left grabs the whole vector - the caret stands before it
    document.WaitTask(document.MoveCaretLeft(true));
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,1 [[{0,0,0,0,0,0},1,2]]") << document.GetEditorState().ToString();
    ASSERT_TRUE(document.ToText() == U"|a|") << ToBasicString(document.ToText());
    //the left bracket joins the selection
    document.WaitTask(document.MoveCaretLeft(true));
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,0 [[{0},0,1]]") << document.GetEditorState().ToString();
}

//The mouse drag selection over |V| must not hang - also with the caret standing on the arrow (a click)
TEST_F(FormulaTest, vector13)
{
    Start(600);

    document.InsertCode(false, true);
    document.WaitTask(document.InsertModuleBrackets(true));
    document.WaitTask(document.InsertVectorElement(true));
    document.InsertString(U"a", true);

    //the caret on the left module bracket
    for (int i = 0; i < 4; ++i)
        document.WaitTask(document.MoveCaretLeft(false));

    ElementPtr open_bracket = document.FindByType(ElementId{0}, ElementType::OPEN_MODULE_BRACKET);
    ASSERT_TRUE(open_bracket != nullptr);
    Rect anchor_rect = open_bracket->GetAbsoluteRect();
    int ax = (anchor_rect.left + anchor_rect.GetRight()) / 2;
    int ay = (anchor_rect.top + anchor_rect.GetBottom()) / 2;

    ElementPtr close_bracket = document.FindByType(ElementId{0}, ElementType::CLOSE_MODULE_BRACKET);
    ASSERT_TRUE(close_bracket != nullptr);
    Rect end_rect = close_bracket->GetAbsoluteRect();
    int ex = end_rect.GetRight() + 20;
    int ey = (end_rect.top + end_rect.GetBottom()) / 2;

    //the drag over the whole construction completes - the loop of the select task must advance
    uint t = document.Select(ax, ay, ex, ey);
    document.WaitTask(t);
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,1 [[{0},0,1]]") << document.GetEditorState().ToString();

    //the pre-state of the original hang: the caret clicked onto the arrow,
    //then the anchor resolution of a new drag walks the states with the caret standing on the arrow
    ElementPtr vector_el = document.FindByType(ElementId{0}, ElementType::VECTOR);
    ASSERT_TRUE(vector_el != nullptr);
    Rect arrow_rect = vector_el->elements->Get(0)->GetAbsoluteRect();
    document.WaitTask(document.MoveCaret((arrow_rect.left + arrow_rect.GetRight()) / 2, (arrow_rect.top + arrow_rect.GetBottom()) / 2, false));
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,1,0 []") << document.GetEditorState().ToString();

    t = document.Select(ax, ay, ex, ey);
    document.WaitTask(t);
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,1 [[{0},0,1]]") << document.GetEditorState().ToString();
}

//The plain walk left-to-right stops before the vector first - also when the vector sits in a fraction
TEST_F(FormulaTest, vector14)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertString(U"x", true);
    document.WaitTask(document.InsertPlus(true));
    document.WaitTask(document.InsertVectorElement(true));
    document.InsertString(U"a", true);

    //from the plus one right stops before the vector, the next right the arrow, then the row
    document.MoveCaretHome(false);
    document.WaitTask(document.MoveCaretEnd(false));
    for (int i = 0; i < 4; ++i)
    {
        document.WaitTask(document.MoveCaretLeft(false));
        std::cout << "left " << i << ": " << document.GetEditorState().ToString() << std::endl;
    }
    document.WaitTask(document.MoveCaretRight(false));
    std::cout << "right 0: " << document.GetEditorState().ToString() << std::endl;
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,2 []") << document.GetEditorState().ToString(); //before the vector
    document.WaitTask(document.MoveCaretRight(false));
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,2,0 []") << document.GetEditorState().ToString(); //the arrow
    document.WaitTask(document.MoveCaretRight(false));
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,2,1,0,0 []") << document.GetEditorState().ToString(); //inside the row

    //the vector in the numerator of a fraction
    document.WaitTask(document.New());
    document.InsertCode(false, true);
    document.WaitTask(document.InsertDivision(true));
    document.WaitTask(document.InsertVectorElement(true)); //the caret starts in the numerator
    document.WaitTask(document.InsertString(U"a", true));
    for (int i = 0; i < 3; ++i)
    {
        document.WaitTask(document.MoveCaretRight(false)); //leave the vector, the bar, into the denominator
        std::cout << "frac right " << i << ": " << document.GetEditorState().ToString() << std::endl;
    }
    document.WaitTask(document.InsertString(U"b", true));
    ASSERT_TRUE(document.ToText() == U"(a)/(b)") << ToBasicString(document.ToText());

    //enter the fraction from the left: the pass stops on the fraction, then before the vector in the numerator,
    //then on the arrow, then enters its row - the caret never jumps straight onto the arrow from the left
    document.WaitTask(document.MoveCaretToDocumentBegin(false));
    document.WaitTask(document.MoveCaretRight(false));
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,0 []") << document.GetEditorState().ToString(); //the fraction
    document.WaitTask(document.MoveCaretRight(false));
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,0,0,0 []") << document.GetEditorState().ToString(); //before the vector
    document.WaitTask(document.MoveCaretRight(false));
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,0,0,0,0 []") << document.GetEditorState().ToString(); //the arrow
    document.WaitTask(document.MoveCaretRight(false));
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,0,0,0,1,0,0 []") << document.GetEditorState().ToString(); //inside its row
}

//A click over the arrow band places the caret on the arrow: right enters the row, Backspace dissolves the vector
TEST_F(FormulaTest, vector15)
{
    Start(600);

    document.InsertCode(false, true);
    document.WaitTask(document.InsertVectorElement(true));
    document.InsertString(U"a", true);

    ElementPtr vector_el = document.FindByType(ElementId{0}, ElementType::VECTOR);
    ASSERT_TRUE(vector_el != nullptr);
    Rect arrow_rect = vector_el->elements->Get(0)->GetAbsoluteRect();
    document.WaitTask(document.MoveCaret((arrow_rect.left + arrow_rect.GetRight()) / 2, (arrow_rect.top + arrow_rect.GetBottom()) / 2, false));
    std::cout << "after arrow click: " << document.GetEditorState().ToString() << std::endl;

    //right from the arrow enters the content row
    document.WaitTask(document.MoveCaretRight(false));
    ASSERT_TRUE(document.GetEditorState().ToString() == "0,0,0,0,0,0,0,1,0,0 []") << document.GetEditorState().ToString();

    //back onto the arrow - Backspace dissolves the vector, the content stays in the containing row
    document.WaitTask(document.MoveCaretLeft(false));
    std::cout << "back on arrow: " << document.GetEditorState().ToString() << std::endl;
    document.WaitTask(document.DeleteElements(true, true));
    ASSERT_TRUE(document.ToText() == U"a") << ToBasicString(document.ToText());
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"\
            "<p>"\
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"\
                    "<mrow>"\
                        "<mi>a</mi>"\
                    "</mrow>"\
                "</math>"\
            "</p>"\
        "</body>") <<
        document.ToHtml();

    document.Undo();
    document.WaitUndo();
    std::this_thread::sleep_for(200ms);
    ASSERT_TRUE(document.ToText() == U"a") << ToBasicString(document.ToText());
}

//Wrap a mid-string selection made right-to-left into the vector (crashed before the wrap was reworked)
TEST_F(FormulaTest, vector10)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertString("abcdef", true);
    std::this_thread::sleep_for(100ms);
    //the caret is at position 4, two shift+lefts select "cd"
    for (int i = 0; i < 2; ++i)
    {
        uint t = document.MoveCaretLeft(false);
        if (i == 1)
            document.WaitTask(t);
    }
    document.WaitTask(document.MoveCaretLeft(true));
    document.WaitTask(document.MoveCaretLeft(true));
    document.WaitTask(document.InsertVectorElement(true));
    std::this_thread::sleep_for(100ms);
    ASSERT_TRUE(document.ToText() == U"abcdef") << ToBasicString(document.ToText());
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState({0, 0, 0, 0, 0, 0, 1, 1, 0, 0})) << document.GetEditorState().ToString();

    document.Undo();
    document.WaitUndo();
    std::this_thread::sleep_for(100ms);
    ASSERT_TRUE(document.ToText() == U"abcdef") << ToBasicString(document.ToText());

    document.Redo();
    document.WaitRedo();
    std::this_thread::sleep_for(100ms);
    ASSERT_TRUE(document.ToText() == U"abcdef") << ToBasicString(document.ToText());
}

}
