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

//Insert paragraph while standing on the equation sign
TEST_F(FormulaTest, equation1)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertString("345", true);
    document.WaitTask(document.InsertEquation(ResultType::REAL, true));
    document.WaitSolver();
    std::this_thread::sleep_for(600ms);
    document.WaitTask(document.InsertParagraph(true));
    ASSERT_TRUE(document.ToHtml() == 
        "<body>"\
            "<p>"\
                "<span style=\"white-space:nowrap; display:inline-block;line-height:2;vertical-align:top;\">"
                    "<math xmlns='http://www.w3.org/1998/Math/MathML'>"\
                        "<mrow>"\
                            "<mrow>"\
                                "<mi>345</mi>"\
                            "</mrow>"\
                            "<mo>=</mo>"\
                            "<mrow>"\
                                "<mrow>"\
                                    "<mi>345.</mi>"\
                                "</mrow>"\
                            "</mrow>"\
                        "</mrow>"\
                    "</math>"\
                    "<br>"
                    "<math xmlns='http://www.w3.org/1998/Math/MathML'>"\
                        "<mrow>"\
                            "<mi></mi>"\
                        "</mrow>"\
                    "</math>"\
                "</span>"
            "</p>"\
        "</body>") <<
        document.ToHtml();
}

//Insert paragraph while standing inside the result - the read-only result is no hindrance, undo returns the caret back into the result
TEST_F(FormulaTest, equation2)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertString("345", true);
    document.WaitTask(document.InsertEquation(ResultType::REAL, true));
    document.WaitSolver();
    std::this_thread::sleep_for(600ms);
    ASSERT_TRUE(document.ToText() == U"345=345.") << ToBasicString(document.ToText());
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState({0, 0, 0, 0, 0, 0, 0, 1})) << document.GetEditorState().ToString(); //the equation sign

    document.WaitTask(document.MoveCaretRight(false)); //into the result
    auto inside = document.GetEditorState();
    ASSERT_FALSE(inside == MakeEditorState({0, 0, 0, 0, 0, 0, 0, 1})) << inside.ToString(); //really inside the result

    document.WaitTask(document.InsertParagraph(true));
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"\
            "<p>"\
                "<span style=\"white-space:nowrap; display:inline-block;line-height:2;vertical-align:top;\">"
                    "<math xmlns='http://www.w3.org/1998/Math/MathML'>"\
                        "<mrow>"\
                            "<mrow>"\
                                "<mi>345</mi>"\
                            "</mrow>"\
                            "<mo>=</mo>"\
                            "<mrow>"\
                                "<mrow>"\
                                    "<mi>345.</mi>"\
                                "</mrow>"\
                            "</mrow>"\
                        "</mrow>"\
                    "</math>"\
                    "<br>"
                    "<math xmlns='http://www.w3.org/1998/Math/MathML'>"\
                        "<mrow>"\
                            "<mi></mi>"\
                        "</mrow>"\
                    "</math>"\
                "</span>"
            "</p>"\
        "</body>") <<
        document.ToHtml();

    //the caret returns to the nearest logical position: the start of the left part of the equation
    document.Undo();
    document.WaitUndo();
    document.WaitSolver();
    std::this_thread::sleep_for(600ms);
    ASSERT_TRUE(document.ToText() == U"345=345.") << ToBasicString(document.ToText());
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState({0, 0, 0, 0, 0, 0, 0, 0, 0, 0})) << document.GetEditorState().ToString();

    document.Redo();
    document.WaitRedo();
    std::this_thread::sleep_for(200ms);
    ASSERT_TRUE(document.ToText() == U"345=345.\n") << ToBasicString(document.ToText());
}

//Insert paragraph from inside the result splits the line after the equation - the elements typed after it move to the new line
TEST_F(FormulaTest, equation3)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertString("345", true);
    document.WaitTask(document.InsertEquation(ResultType::REAL, true));
    document.WaitSolver();
    std::this_thread::sleep_for(600ms);
    ASSERT_TRUE(document.ToText() == U"345=345.") << ToBasicString(document.ToText());

    document.WaitTask(document.MoveCaretRight(false)); //into the result
    auto inside = document.GetEditorState();
    document.WaitTask(document.MoveCaretHome(false)); //out of the result, to the start of the line
    document.MoveCaretEnd(false); //to the end of the line, right of the equation
    document.WaitTask(document.InsertString("x", true));
    ASSERT_TRUE(document.ToText() == U"345=345.x") << ToBasicString(document.ToText());

    document.SetEditorState(inside); //back into the result
    document.WaitTask(document.InsertParagraph(true));
    ASSERT_TRUE(document.ToText() == U"345=345.\nx") << ToBasicString(document.ToText());

    document.Undo();
    document.WaitUndo();
    document.WaitSolver();
    std::this_thread::sleep_for(600ms);
    ASSERT_TRUE(document.ToText() == U"345=345.x") << ToBasicString(document.ToText());
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState({0, 0, 0, 0, 0, 0, 0, 0, 0, 0})) << document.GetEditorState().ToString();

    std::this_thread::sleep_for(600ms); //let the regenerated result settle before the redo
    document.Redo();
    document.WaitRedo();
    std::this_thread::sleep_for(600ms); //no re-solve is dispatched after the redo - the equation keeps its result
    ASSERT_TRUE(document.ToText() == U"345=345.\nx") << ToBasicString(document.ToText());
}

//Insert paragraph from inside an error result
TEST_F(FormulaTest, equation4)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertString("x", true);
    document.WaitTask(document.InsertEquation(ResultType::REAL, true));
    document.WaitSolver();
    std::this_thread::sleep_for(600ms);
    ASSERT_TRUE(document.ToText() == U"x=Unknown identifier") << ToBasicString(document.ToText());

    document.WaitTask(document.MoveCaretRight(false)); //into the error result
    document.WaitTask(document.InsertParagraph(true));
    ASSERT_TRUE(document.ToText() == U"x=Unknown identifier\n") << ToBasicString(document.ToText());
}

//Typing inside the result is still rejected - only the paragraph insert ignores the read-only flag
TEST_F(FormulaTest, equation5)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertString("345", true);
    document.WaitTask(document.InsertEquation(ResultType::REAL, true));
    document.WaitSolver();
    std::this_thread::sleep_for(600ms);

    document.WaitTask(document.MoveCaretRight(false)); //into the result
    auto inside = document.GetEditorState();
    document.WaitTask(document.InsertString("5", true));
    std::this_thread::sleep_for(200ms);
    ASSERT_TRUE(document.ToText() == U"345=345.") << ToBasicString(document.ToText());
    ASSERT_TRUE(document.GetEditorState() == inside) << document.GetEditorState().ToString();
}

//Undo of a paragraph inserted from inside the result of a middle line returns the caret to that line
TEST_F(FormulaTest, equation6)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertString("1", true);
    document.InsertPlus(true);
    document.InsertString("1", true);
    document.WaitTask(document.InsertEquation(ResultType::REAL, true));
    document.WaitSolver();
    document.MoveCaretEnd(false);
    document.WaitTask(document.InsertParagraph(true));

    //the second line gets a multi-row complex result
    document.InsertSquareRoot(true);
    document.InsertString("i", true);
    document.WaitTask(document.MoveCaretRight(false));
    document.WaitTask(document.InsertEquation(ResultType::COMPLEX, true));
    document.WaitSolver();
    document.WaitTask(document.MoveCaretRight(false)); //into the first row of the result
    document.WaitTask(document.MoveCaretDown(false)); //into the second row
    auto inside = document.GetEditorState();
    document.WaitTask(document.MoveCaretHome(false)); //out of the result, to the start of the line
    document.MoveCaretEnd(false);
    document.WaitTask(document.InsertParagraph(true));
    document.InsertString("3", true);
    document.InsertPlus(true);
    document.InsertString("3", true);
    document.WaitTask(document.InsertEquation(ResultType::REAL, true));
    document.WaitSolver();
    std::this_thread::sleep_for(600ms);
    ASSERT_TRUE(document.ToText() == U"1+1=2.\nsqrt(i)=0.707+0.707i,-0.707-0.707i\n3+3=6.") << ToBasicString(document.ToText());

    document.SetEditorState(inside); //into the second row of the second line's result
    document.WaitTask(document.InsertParagraph(true));
    ASSERT_TRUE(document.ToText() == U"1+1=2.\nsqrt(i)=0.707+0.707i,-0.707-0.707i\n\n3+3=6.") << ToBasicString(document.ToText());

    //undo returns the caret to the equation of the second line (its first stop)
    document.Undo();
    document.WaitUndo();
    document.WaitSolver();
    std::this_thread::sleep_for(600ms);
    ASSERT_TRUE(document.ToText() == U"1+1=2.\nsqrt(i)=0.707+0.707i,-0.707-0.707i\n3+3=6.") << ToBasicString(document.ToText());
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState({0, 0, 0, 0, 1, 0, 0, 0, 0})) << document.GetEditorState().ToString();
}

}
