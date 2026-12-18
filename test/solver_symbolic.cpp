/*
 * Yutovo Editor
 * Copyright (C) 2022-2026 Yutovo developers. All rights reserved.
 * This file is a part of the Yutovo project
 * SPDX-License-Identifier: GPL-3.0-only
 */

#include <gtest/gtest.h>
#include <functional>
#include "mock.h"
#include "style.h"
#include "formulas/result.h"

namespace yutovo_test
{

using namespace yutovo;
using namespace yutovo_solver;
using namespace std::chrono_literals;

TEST_F(SolverSymbolicTest, solver1)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertString("x", true);
    document.InsertPlus(true);
    document.InsertString("1", true);
    document.WaitTask(document.InsertEquation(ResultType::SYMBOLIC_REAL, true));
    document.WaitSolver();
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<p>"
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"
                    "<mrow>"
                        "<mrow>"
                            "<mi>x</mi>"
                            "<mo>+</mo>"
                            "<mi>1</mi>"
                        "</mrow>"
                        "<mo>=</mo>"
                        "<mrow>"
                            "<mrow>"
                                "<mi>1</mi>"
                                "<mo>+</mo>"
                                "<mi>x</mi>"
                            "</mrow>"
                        "</mrow>"
                    "</mrow>"
                "</math>"
            "</p>"
        "</body>") <<
        document.ToHtml();
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState({0, 0, 0, 0, 0, 0, 0, 1})) << document.GetEditorState().ToString();

    document.Undo();
    document.WaitUndo();
    std::this_thread::sleep_for(200ms);
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<p>"
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"
                    "<mrow>"
                        "<mi>x</mi>"
                        "<mo>+</mo>"
                        "<mi>1</mi>"
                    "</mrow>"
                "</math>"
            "</p>"
        "</body>") <<
        document.ToHtml();
}

TEST_F(SolverSymbolicTest, solver2)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertString("sin", true);
    document.InsertOpenRoundBracket(true);
    document.InsertString("x", true);
    document.InsertCloseRoundBracket(true);
    document.WaitTask(document.InsertEquation(ResultType::SYMBOLIC_REAL, true));
    document.WaitSolver();
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<p>"
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"
                    "<mrow>"
                        "<mrow>"
                            "<mi>sin</mi>"
                            "<mo>(</mo>"
                            "<mi>x</mi>"
                            "<mo>)</mo>"
                        "</mrow>"
                        "<mo>=</mo>"
                        "<mrow>"
                            "<mrow>"
                                "<mi>sin</mi>"
                                "<mo>(</mo>"
                                "<mi>x</mi>"
                                "<mo>)</mo>"
                            "</mrow>"
                        "</mrow>"
                    "</mrow>"
                "</math>"
            "</p>"
        "</body>") <<
        document.ToHtml();
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState({0, 0, 0, 0, 0, 0, 0, 1})) << document.GetEditorState().ToString();

    document.Undo();
    document.WaitUndo();
    std::this_thread::sleep_for(200ms);
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<p>"
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"
                    "<mrow>"
                        "<mi>sin</mi>"
                        "<mo>(</mo>"
                        "<mi>x</mi>"
                        "<mo>)</mo>"
                    "</mrow>"
                "</math>"
            "</p>"
        "</body>") <<
        document.ToHtml();
}

TEST_F(SolverSymbolicTest, solver3)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertString("derivative", true);
    document.InsertOpenRoundBracket(true);
    document.InsertString("x", true);
    document.InsertPower(true);
    document.InsertString("2", true);
    document.WaitTask(document.MoveCaretRight(false));
    document.InsertComma(true);
    document.InsertString("x", true);
    document.InsertCloseRoundBracket(true);
    document.WaitTask(document.InsertEquation(ResultType::SYMBOLIC_REAL, true));
    document.WaitSolver();
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<p>"
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"
                    "<mrow>"
                        "<mrow>"
                            "<mi>derivative</mi>"
                            "<mo>(</mo>"
                            "<msup>"
                                "<mrow>"
                                    "<mi>x</mi>"
                                "</mrow>"
                                "<mrow>"
                                    "<mi>2</mi>"
                                "</mrow>"
                            "</msup>"
                            "<mo>,</mo>"
                            "<mi>x</mi>"
                            "<mo>)</mo>"
                        "</mrow>"
                        "<mo>=</mo>"
                        "<mrow>"
                            "<mrow>"
                                "<mi>2</mi>"
                                "<mo>×</mo>"
                                "<mi>x</mi>"
                            "</mrow>"
                        "</mrow>"
                    "</mrow>"
                "</math>"
            "</p>"
        "</body>") <<
        document.ToHtml();
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState({0, 0, 0, 0, 0, 0, 0, 1})) << document.GetEditorState().ToString();

    document.Undo();
    document.WaitUndo();
    std::this_thread::sleep_for(200ms);
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<p>"
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"
                    "<mrow>"
                        "<mi>derivative</mi>"
                        "<mo>(</mo>"
                        "<msup>"
                            "<mrow>"
                                "<mi>x</mi>"
                            "</mrow>"
                            "<mrow>"
                                "<mi>2</mi>"
                            "</mrow>"
                        "</msup>"
                        "<mo>,</mo>"
                        "<mi>x</mi>"
                        "<mo>)</mo>"
                    "</mrow>"
                "</math>"
            "</p>"
        "</body>") <<
        document.ToHtml();
}

TEST_F(SolverSymbolicTest, solver4)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertString("expand", true);
    document.InsertOpenRoundBracket(true);
    document.InsertString("pow", true);
    document.InsertOpenRoundBracket(true);
    document.InsertOpenRoundBracket(true);
    document.InsertString("x", true);
    document.InsertPlus(true);
    document.InsertString("1", true);
    document.InsertCloseRoundBracket(true);
    document.InsertComma(true);
    document.InsertString("2", true);
    document.InsertCloseRoundBracket(true);
    document.InsertCloseRoundBracket(true);
    document.WaitTask(document.InsertEquation(ResultType::SYMBOLIC_REAL, true));
    document.WaitSolver();
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<p>"
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"
                    "<mrow>"
                        "<mrow>"
                            "<mi>expand</mi>"
                            "<mo>(</mo>"
                            "<mi>pow</mi>"
                            "<mo>(</mo>"
                            "<mo>(</mo>"
                            "<mi>x</mi>"
                            "<mo>+</mo>"
                            "<mi>1</mi>"
                            "<mo>)</mo>"
                            "<mo>,</mo>"
                            "<mi>2</mi>"
                            "<mo>)</mo>"
                            "<mo>)</mo>"
                        "</mrow>"
                        "<mo>=</mo>"
                        "<mrow>"
                            "<mrow>"
                                "<mi>1</mi>"
                                "<mo>+</mo>"
                                "<mi>2</mi>"
                                "<mo>×</mo>"
                                "<mi>x</mi>"
                                "<mo>+</mo>"
                                "<msup>"
                                    "<mrow>"
                                        "<mi>x</mi>"
                                    "</mrow>"
                                    "<mrow>"
                                        "<mi>2</mi>"
                                    "</mrow>"
                                "</msup>"
                            "</mrow>"
                        "</mrow>"
                    "</mrow>"
                "</math>"
            "</p>"
        "</body>") <<
        document.ToHtml();
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState({0, 0, 0, 0, 0, 0, 0, 1})) << document.GetEditorState().ToString();

    document.Undo();
    document.WaitUndo();
    std::this_thread::sleep_for(200ms);
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<p>"
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"
                    "<mrow>"
                        "<mi>expand</mi>"
                        "<mo>(</mo>"
                        "<mi>pow</mi>"
                        "<mo>(</mo>"
                        "<mo>(</mo>"
                        "<mi>x</mi>"
                        "<mo>+</mo>"
                        "<mi>1</mi>"
                        "<mo>)</mo>"
                        "<mo>,</mo>"
                        "<mi>2</mi>"
                        "<mo>)</mo>"
                        "<mo>)</mo>"
                    "</mrow>"
                "</math>"
            "</p>"
        "</body>") <<
        document.ToHtml();
}

TEST_F(SolverSymbolicTest, solver5)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertString("subs", true);
    document.InsertOpenRoundBracket(true);
    document.InsertString("x", true);
    document.InsertPower(true);
    document.InsertString("2", true);
    document.WaitTask(document.MoveCaretRight(false));
    document.InsertComma(true);
    document.InsertString("x", true);
    document.InsertComma(true);
    document.InsertString("5", true);
    document.InsertCloseRoundBracket(true);
    document.WaitTask(document.InsertEquation(ResultType::SYMBOLIC_REAL, true));
    document.WaitSolver();
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<p>"
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"
                    "<mrow>"
                        "<mrow>"
                            "<mi>subs</mi>"
                            "<mo>(</mo>"
                            "<msup>"
                                "<mrow>"
                                    "<mi>x</mi>"
                                "</mrow>"
                                "<mrow>"
                                    "<mi>2</mi>"
                                "</mrow>"
                            "</msup>"
                            "<mo>,</mo>"
                            "<mi>x</mi>"
                            "<mo>,</mo>"
                            "<mi>5</mi>"
                            "<mo>)</mo>"
                        "</mrow>"
                        "<mo>=</mo>"
                        "<mrow>"
                            "<mrow>"
                                "<mi>25</mi>"
                            "</mrow>"
                        "</mrow>"
                    "</mrow>"
                "</math>"
            "</p>"
        "</body>") <<
        document.ToHtml();
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState({0, 0, 0, 0, 0, 0, 0, 1})) << document.GetEditorState().ToString();

    document.Undo();
    document.WaitUndo();
    std::this_thread::sleep_for(200ms);
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<p>"
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"
                    "<mrow>"
                        "<mi>subs</mi>"
                        "<mo>(</mo>"
                        "<msup>"
                            "<mrow>"
                                "<mi>x</mi>"
                            "</mrow>"
                            "<mrow>"
                                "<mi>2</mi>"
                            "</mrow>"
                        "</msup>"
                        "<mo>,</mo>"
                        "<mi>x</mi>"
                        "<mo>,</mo>"
                        "<mi>5</mi>"
                        "<mo>)</mo>"
                    "</mrow>"
                "</math>"
            "</p>"
        "</body>") <<
        document.ToHtml();
}

TEST_F(SolverSymbolicTest, solver6)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertString("x", true);
    document.InsertPlus(true);
    document.InsertString("1", true);
    document.InsertDivision(true);
    document.InsertString("2", true);
    document.WaitTask(document.MoveCaretRight(false));
    document.WaitTask(document.InsertEquation(ResultType::SYMBOLIC_REAL, true));
    document.WaitSolver();
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<p>"
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"
                    "<mrow>"
                        "<mrow>"
                            "<mi>x</mi>"
                            "<mo>+</mo>"
                            "<mfrac>"
                                "<mrow>"
                                    "<mi>1</mi>"
                                "</mrow>"
                                "<mrow>"
                                    "<mi>2</mi>"
                                "</mrow>"
                            "</mfrac>"
                        "</mrow>"
                        "<mo>=</mo>"
                        "<mrow>"
                            "<mrow>"
                                "<mi>0.5</mi>"
                                "<mo>+</mo>"
                                "<mi>x</mi>"
                            "</mrow>"
                        "</mrow>"
                    "</mrow>"
                "</math>"
            "</p>"
        "</body>") <<
        document.ToHtml();

    document.Undo();
    document.WaitUndo();
    std::this_thread::sleep_for(200ms);
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<p>"
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"
                    "<mrow>"
                        "<mi>x</mi>"
                        "<mo>+</mo>"
                        "<mfrac>"
                            "<mrow>"
                                "<mi>1</mi>"
                            "</mrow>"
                            "<mrow>"
                                "<mi>2</mi>"
                            "</mrow>"
                        "</mfrac>"
                    "</mrow>"
                "</math>"
            "</p>"
        "</body>") <<
        document.ToHtml();
}

TEST_F(SolverSymbolicTest, solver7)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertString("x", true);
    document.InsertPlus(true);
    document.InsertString("1", true);
    document.InsertPlus(true);
    document.InsertString("i", true);
    document.WaitTask(document.InsertEquation(ResultType::SYMBOLIC_REAL, true));
    document.WaitSolver();
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<p>"
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"
                    "<mrow>"
                        "<mrow>"
                            "<mi>x</mi>"
                            "<mo>+</mo>"
                            "<mi>1</mi>"
                            "<mo>+</mo>"
                            "<mi>i</mi>"
                        "</mrow>"
                        "<mo>=</mo>"
                        "<mrow>"
                            "<mrow>"
                                "<mi>1</mi>"
                                "<mo>+</mo>"
                                "<mi>i</mi>"
                                "<mo>+</mo>"
                                "<mi>x</mi>"
                            "</mrow>"
                        "</mrow>"
                    "</mrow>"
                "</math>"
            "</p>"
        "</body>") <<
        document.ToHtml();

    document.Undo();
    document.WaitUndo();
    std::this_thread::sleep_for(200ms);
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<p>"
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"
                    "<mrow>"
                        "<mi>x</mi>"
                        "<mo>+</mo>"
                        "<mi>1</mi>"
                        "<mo>+</mo>"
                        "<mi>i</mi>"
                    "</mrow>"
                "</math>"
            "</p>"
        "</body>") <<
        document.ToHtml();
}

TEST_F(SolverSymbolicTest, solver8)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertString("1", true);
    document.InsertDivision(true);
    document.InsertString("x", true);
    document.WaitTask(document.MoveCaretRight(false));
    document.WaitTask(document.InsertEquation(ResultType::SYMBOLIC_REAL, true));
    document.WaitSolver();
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<p>"
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"
                    "<mrow>"
                        "<mrow>"
                            "<mfrac>"
                                "<mrow>"
                                    "<mi>1</mi>"
                                "</mrow>"
                                "<mrow>"
                                    "<mi>x</mi>"
                                "</mrow>"
                            "</mfrac>"
                        "</mrow>"
                        "<mo>=</mo>"
                        "<mrow>"
                            "<mfrac>"
                                "<mrow>"
                                    "<mi>1</mi>"
                                "</mrow>"
                                "<mrow>"
                                    "<mi>x</mi>"
                                "</mrow>"
                            "</mfrac>"
                        "</mrow>"
                    "</mrow>"
                "</math>"
            "</p>"
        "</body>") <<
        document.ToHtml();

    document.Undo();
    document.WaitUndo();
    std::this_thread::sleep_for(200ms);
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<p>"
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"
                    "<mrow>"
                        "<mfrac>"
                            "<mrow>"
                                "<mi>1</mi>"
                            "</mrow>"
                            "<mrow>"
                                "<mi>x</mi>"
                            "</mrow>"
                        "</mfrac>"
                    "</mrow>"
                "</math>"
            "</p>"
        "</body>") <<
        document.ToHtml();
}

TEST_F(SolverSymbolicTest, solver9)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertString("x", true);
    document.InsertPower(true);
    document.InsertString("-1", true);
    document.WaitTask(document.MoveCaretRight(false));
    document.WaitTask(document.InsertEquation(ResultType::SYMBOLIC_REAL, true));
    document.WaitSolver();
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<p>"
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"
                    "<mrow>"
                        "<mrow>"
                            "<msup>"
                                "<mrow>"
                                    "<mi>x</mi>"
                                "</mrow>"
                                "<mrow>"
                                    "<mi>-1</mi>"
                                "</mrow>"
                            "</msup>"
                        "</mrow>"
                        "<mo>=</mo>"
                        "<mrow>"
                            "<mfrac>"
                                "<mrow>"
                                    "<mi>1</mi>"
                                "</mrow>"
                                "<mrow>"
                                    "<mi>x</mi>"
                                "</mrow>"
                            "</mfrac>"
                        "</mrow>"
                    "</mrow>"
                "</math>"
            "</p>"
        "</body>") <<
        document.ToHtml();

    document.Undo();
    document.WaitUndo();
    std::this_thread::sleep_for(200ms);
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<p>"
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"
                    "<mrow>"
                        "<msup>"
                            "<mrow>"
                                "<mi>x</mi>"
                            "</mrow>"
                            "<mrow>"
                                "<mi>-1</mi>"
                            "</mrow>"
                        "</msup>"
                    "</mrow>"
                "</math>"
            "</p>"
        "</body>") <<
        document.ToHtml();
}

TEST_F(SolverSymbolicTest, solver10)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertString("x", true);
    document.InsertPlus(true);
    document.InsertString("1", true);
    document.InsertDivision(true);
    document.InsertString("2", true);
    document.WaitTask(document.MoveCaretRight(false));
    document.WaitTask(document.InsertEquation(ResultType::SYMBOLIC_RATIONAL, true));
    document.WaitSolver();
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<p>"
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"
                    "<mrow>"
                        "<mrow>"
                            "<mi>x</mi>"
                            "<mo>+</mo>"
                            "<mfrac>"
                                "<mrow>"
                                    "<mi>1</mi>"
                                "</mrow>"
                                "<mrow>"
                                    "<mi>2</mi>"
                                "</mrow>"
                            "</mfrac>"
                        "</mrow>"
                        "<mo>=</mo>"
                        "<mrow>"
                            "<mrow>"
                                "<mfrac>"
                                    "<mrow>"
                                        "<mi>1</mi>"
                                    "</mrow>"
                                    "<mrow>"
                                        "<mi>2</mi>"
                                    "</mrow>"
                                "</mfrac>"
                                "<mo>+</mo>"
                                "<mi>x</mi>"
                            "</mrow>"
                        "</mrow>"
                    "</mrow>"
                "</math>"
            "</p>"
        "</body>") <<
        document.ToHtml();

    document.Undo();
    document.WaitUndo();
    std::this_thread::sleep_for(200ms);
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<p>"
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"
                    "<mrow>"
                        "<mi>x</mi>"
                        "<mo>+</mo>"
                        "<mfrac>"
                            "<mrow>"
                                "<mi>1</mi>"
                            "</mrow>"
                            "<mrow>"
                                "<mi>2</mi>"
                            "</mrow>"
                        "</mfrac>"
                    "</mrow>"
                "</math>"
            "</p>"
        "</body>") <<
        document.ToHtml();
}

TEST_F(SolverSymbolicTest, solver11)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertString("x", true);
    document.InsertPlus(true);
    document.InsertString("1", true);
    document.InsertPlus(true);
    document.InsertString("i", true);
    document.WaitTask(document.InsertEquation(ResultType::SYMBOLIC_COMPLEX, true));
    document.WaitSolver();
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<p>"
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"
                    "<mrow>"
                        "<mrow>"
                            "<mi>x</mi>"
                            "<mo>+</mo>"
                            "<mi>1</mi>"
                            "<mo>+</mo>"
                            "<mi>i</mi>"
                        "</mrow>"
                        "<mo>=</mo>"
                        "<mrow>"
                            "<mrow>"
                                "<mi>1</mi>"
                                "<mo>+</mo>"
                                "<mi>i</mi>"
                                "<mo>+</mo>"
                                "<mi>x</mi>"
                            "</mrow>"
                        "</mrow>"
                    "</mrow>"
                "</math>"
            "</p>"
        "</body>") <<
        document.ToHtml();

    document.Undo();
    document.WaitUndo();
    std::this_thread::sleep_for(200ms);
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<p>"
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"
                    "<mrow>"
                        "<mi>x</mi>"
                        "<mo>+</mo>"
                        "<mi>1</mi>"
                        "<mo>+</mo>"
                        "<mi>i</mi>"
                    "</mrow>"
                "</math>"
            "</p>"
        "</body>") <<
        document.ToHtml();
}

TEST_F(SolverSymbolicTest, solver12)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertString("y", true);
    document.InsertPlus(true);
    document.InsertString("y", true);
    document.InsertDivision(true);
    document.InsertString("3", true);
    document.WaitTask(document.MoveCaretRight(false));
    document.WaitTask(document.InsertEquation(ResultType::SYMBOLIC_REAL, true));
    document.WaitSolver();
    ASSERT_TRUE(document.ToText() == U"y+(y)/(3)=1.333*y") << ToBasicString(document.ToText());

    document.Undo();
    document.WaitUndo();
    std::this_thread::sleep_for(200ms);
    ASSERT_TRUE(document.ToText() == U"y+(y)/(3)") << ToBasicString(document.ToText());
}

TEST_F(SolverSymbolicTest, solver13)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertString("y", true);
    document.InsertPlus(true);
    document.InsertString("1", true);
    document.InsertDivision(true);
    document.InsertString("3", true);
    document.WaitTask(document.MoveCaretRight(false));
    document.WaitTask(document.InsertEquation(ResultType::SYMBOLIC_REAL, true));
    document.WaitSolver();
    ASSERT_TRUE(document.ToText() == U"y+(1)/(3)=0.333+y") << ToBasicString(document.ToText());

    document.WaitTask(document.MoveCaretRight(false));
    auto id = document.FindCurrentParentByType(ElementType::SYMBOLIC_REAL_RESULT);
    ASSERT_FALSE(id.empty());
    document.WaitTask(document.SetPrecision(id, 1, true));
    document.WaitSolver();
    ASSERT_TRUE(document.ToText() == U"y+(1)/(3)=0.3+y") << ToBasicString(document.ToText());

    document.Undo();
    document.WaitUndo();
    std::this_thread::sleep_for(2s);
    ASSERT_TRUE(document.ToText() == U"y+(1)/(3)=0.333+y") << ToBasicString(document.ToText());
}

TEST_F(SolverSymbolicTest, solver14)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertString("y", true);
    document.InsertPlus(true);
    document.InsertString("7", true);
    document.InsertDivision(true);
    document.InsertString("3", true);
    document.WaitTask(document.MoveCaretRight(false));
    document.WaitTask(document.InsertEquation(ResultType::SYMBOLIC_REAL, true));
    document.WaitSolver();
    ASSERT_TRUE(document.ToText() == U"y+(7)/(3)=2.333+y") << ToBasicString(document.ToText());

    document.WaitTask(document.MoveCaretRight(false));
    auto id = document.FindCurrentParentByType(ElementType::SYMBOLIC_REAL_RESULT);
    ASSERT_FALSE(id.empty());
    document.WaitTask(document.SetPrecision(id, 7, true));
    document.WaitSolver();
    std::this_thread::sleep_for(1s);
    ASSERT_TRUE(document.ToText() == U"y+(7)/(3)=2.3333333+y") << ToBasicString(document.ToText());
}

TEST_F(SolverSymbolicTest, solver15)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertString("subs", true);
    document.InsertOpenRoundBracket(true);
    document.InsertString("yy", true);
    document.InsertPower(true);
    document.InsertString("3", true);
    document.WaitTask(document.MoveCaretRight(false));
    document.InsertComma(true);
    document.InsertString("yy", true);
    document.InsertComma(true);
    document.InsertString("5", true);
    document.InsertCloseRoundBracket(true);
    document.WaitTask(document.InsertEquation(ResultType::SYMBOLIC_REAL, true));
    document.WaitSolver();
    ASSERT_TRUE(document.ToText() == U"subs(pow(yy,3),yy,5)=125") << ToBasicString(document.ToText());
}

TEST_F(SolverSymbolicTest, solver16)
{
    Start(600);

    document.WaitTask(document.SetLocale(yutovo_calculator::Language::Russian, true));
    document.InsertCode(false, true);
    document.InsertString("123.", true);
    document.InsertString(" ", true);
    document.InsertString("ее", true);
    document.WaitTask(document.InsertEquation(ResultType::SYMBOLIC_REAL, true));
    document.WaitSolver();
    ASSERT_TRUE(document.ToText() == U"123.ее=123*ее") << ToBasicString(document.ToText());
}

TEST_F(SolverSymbolicTest, solver17)
{
    Start(600);

    document.WaitTask(document.SetLocale(yutovo_calculator::Language::Russian, true));
    document.InsertCode(false, true);
    document.InsertString("123.", true);
    document.InsertString(" ", true);
    document.InsertString("ее", true);
    document.InsertDivision(true);
    document.InsertString("п", true);
    document.WaitTask(document.MoveCaretRight(false));
    document.WaitTask(document.InsertEquation(ResultType::SYMBOLIC_REAL, true));
    document.WaitSolver();
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<p>"
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"
                    "<mrow>"
                        "<mrow>"
                            "<mi>123.</mi>"
                            "<mfrac>"
                                "<mrow>"
                                    "<mi>ее</mi>"
                                "</mrow>"
                                "<mrow>"
                                    "<mi>п</mi>"
                                "</mrow>"
                            "</mfrac>"
                        "</mrow>"
                        "<mo>=</mo>"
                        "<mrow>"
                            "<mfrac>"
                                "<mrow>"
                                    "<mi>123</mi>"
                                    "<mo>×</mo>"
                                    "<mi>ее</mi>"
                                "</mrow>"
                                "<mrow>"
                                    "<mi>п</mi>"
                                "</mrow>"
                            "</mfrac>"
                        "</mrow>"
                    "</mrow>"
                "</math>"
            "</p>"
        "</body>") <<
        document.ToHtml();
}

TEST_F(SolverSymbolicTest, solver18)
{
    Start(600);

    document.WaitTask(document.SetLocale(yutovo_calculator::Language::Russian, true));
    document.InsertCode(false, true);
    document.InsertString("4", true);
    document.InsertString(" ", true);
    document.InsertString("м", true);
    document.InsertDivision(true);
    document.InsertString("с", true);
    document.WaitTask(document.MoveCaretRight(false));
    document.WaitTask(document.InsertEquation(ResultType::SYMBOLIC_REAL, true));
    document.WaitSolver();
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<p>"
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"
                    "<mrow>"
                        "<mrow>"
                            "<mi>4</mi>"
                            "<mfrac>"
                                "<mrow>"
                                    "<mi>м</mi>"
                                "</mrow>"
                                "<mrow>"
                                    "<mi>с</mi>"
                                "</mrow>"
                            "</mfrac>"
                        "</mrow>"
                        "<mo>=</mo>"
                        "<mrow>"
                            "<mfrac>"
                                "<mrow>"
                                    "<mi>4</mi>"
                                    "<mo>×</mo>"
                                    "<mi>м</mi>"
                                "</mrow>"
                                "<mrow>"
                                    "<mi>с</mi>"
                                "</mrow>"
                            "</mfrac>"
                        "</mrow>"
                    "</mrow>"
                "</math>"
            "</p>"
        "</body>") <<
        document.ToHtml();
}

TEST_F(SolverSymbolicTest, solver19)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertString("1.23456789", true);
    document.WaitTask(document.InsertEquation(ResultType::SYMBOLIC_REAL, true));
    document.WaitSolver();
    ASSERT_TRUE(document.ToText() == U"1.23456789=1.235") << ToBasicString(document.ToText());
}

TEST_F(SolverSymbolicTest, solver20)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertString("12345", true);
    document.WaitTask(document.InsertEquation(ResultType::SYMBOLIC_REAL, true));
    document.WaitSolver();
    document.WaitTask(document.SetExp({0, 0, 0, 0, 0, 0, 0, 2, 0, 0}, 2, true));
    document.WaitSolver();
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<p>"
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"
                    "<mrow>"
                        "<mrow>"
                            "<mi>12345</mi>"
                        "</mrow>"
                        "<mo>=</mo>"
                        "<mrow>"
                            "<mrow>"
                                "<mi>1.234</mi>"
                                "<mo>×</mo>"
                                "<msup>"
                                    "<mrow>"
                                        "<mi>10</mi>"
                                    "</mrow>"
                                    "<mrow>"
                                        "<mi>4</mi>"
                                    "</mrow>"
                                "</msup>"
                            "</mrow>"
                        "</mrow>"
                    "</mrow>"
                "</math>"
            "</p>"
        "</body>") <<
        document.ToHtml();
}

TEST_F(SolverSymbolicTest, solver21)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertString("12345", true);
    document.WaitTask(document.InsertEquation(ResultType::SYMBOLIC_REAL, true));
    document.WaitSolver();
    document.WaitTask(document.SetExp({0, 0, 0, 0, 0, 0, 0, 2, 0, 0}, 10, true));
    document.WaitSolver();
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<p>"
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"
                    "<mrow>"
                        "<mrow>"
                            "<mi>12345</mi>"
                        "</mrow>"
                        "<mo>=</mo>"
                        "<mrow>"
                            "<mrow>"
                                "<mi>12345</mi>"
                            "</mrow>"
                        "</mrow>"
                    "</mrow>"
                "</math>"
            "</p>"
        "</body>") <<
        document.ToHtml();
}

TEST_F(SolverSymbolicTest, solver22)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertString("12345", true);
    document.InsertPlus(true);
    document.InsertString("67890", true);
    document.InsertString("i", true);
    document.WaitTask(document.InsertEquation(ResultType::SYMBOLIC_COMPLEX, true));
    document.WaitSolver();
    document.WaitTask(document.SetExp({0, 0, 0, 0, 0, 0, 0, 2, 0, 0}, 2, true));
    document.WaitSolver();
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<p>"
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"
                    "<mrow>"
                        "<mrow>"
                            "<mi>12345</mi>"
                            "<mo>+</mo>"
                            "<mi>67890i</mi>"
                        "</mrow>"
                        "<mo>=</mo>"
                        "<mrow>"
                            "<mrow>"
                                "<mi>1.234</mi>"
                                "<mo>×</mo>"
                                "<msup>"
                                    "<mrow>"
                                        "<mi>10</mi>"
                                    "</mrow>"
                                    "<mrow>"
                                        "<mi>4</mi>"
                                    "</mrow>"
                                "</msup>"
                                "<mo>+</mo>"
                                "<mi>6.789</mi>"
                                "<mo>×</mo>"
                                "<msup>"
                                    "<mrow>"
                                        "<mi>10</mi>"
                                    "</mrow>"
                                    "<mrow>"
                                        "<mi>4</mi>"
                                    "</mrow>"
                                "</msup>"
                                "<mo>×</mo>"
                                "<mi>i</mi>"
                            "</mrow>"
                        "</mrow>"
                    "</mrow>"
                "</math>"
            "</p>"
        "</body>") <<
        document.ToHtml();
}

//Symbolic real result under the German locale
TEST_F(SolverSymbolicTest, solver23)
{
    Start(600);

    document.WaitTask(document.SetLocale(yutovo_calculator::Language::German, true));
    document.WaitTask(document.InsertDerivative(U"d", 1, true));
    document.InsertString("x", true);
    document.InsertPower(true);
    document.InsertString("2", true);
    document.WaitTask(document.MoveCaretDown(false));
    document.WaitTask(document.MoveCaretDown(false));
    document.InsertString("x", true);
    document.WaitTask(document.MoveCaretRight(false));
    document.WaitTask(document.InsertEquation(ResultType::SYMBOLIC_REAL, true));
    document.WaitSolver();
    std::this_thread::sleep_for(600ms);
    ASSERT_TRUE(document.ToText() == U"derivative(pow(x,2),x)=2*x") << ToBasicString(document.ToText());
}

//Symbolic real result under the French locale
TEST_F(SolverSymbolicTest, solver24)
{
    Start(600);

    document.WaitTask(document.SetLocale(yutovo_calculator::Language::French, true));
    document.WaitTask(document.InsertDerivative(U"d", 1, true));
    document.InsertString("x", true);
    document.InsertPower(true);
    document.InsertString("2", true);
    document.WaitTask(document.MoveCaretDown(false));
    document.WaitTask(document.MoveCaretDown(false));
    document.InsertString("x", true);
    document.WaitTask(document.MoveCaretRight(false));
    document.WaitTask(document.InsertEquation(ResultType::SYMBOLIC_REAL, true));
    document.WaitSolver();
    std::this_thread::sleep_for(600ms);
    ASSERT_TRUE(document.ToText() == U"derivative(pow(x,2),x)=2*x") << ToBasicString(document.ToText());
}

//Symbolic real result under the Italian locale
TEST_F(SolverSymbolicTest, solver25)
{
    Start(600);

    document.WaitTask(document.SetLocale(yutovo_calculator::Language::Italian, true));
    document.WaitTask(document.InsertDerivative(U"d", 1, true));
    document.InsertString("x", true);
    document.InsertPower(true);
    document.InsertString("2", true);
    document.WaitTask(document.MoveCaretDown(false));
    document.WaitTask(document.MoveCaretDown(false));
    document.InsertString("x", true);
    document.WaitTask(document.MoveCaretRight(false));
    document.WaitTask(document.InsertEquation(ResultType::SYMBOLIC_REAL, true));
    document.WaitSolver();
    std::this_thread::sleep_for(600ms);
    ASSERT_TRUE(document.ToText() == U"derivative(pow(x,2),x)=2*x") << ToBasicString(document.ToText());
}

//Symbolic result under the Dutch locale
TEST_F(SolverSymbolicTest, solver26)
{
    Start(600);

    document.WaitTask(document.SetLocale(yutovo_calculator::Language::Dutch, true));
    document.WaitTask(document.InsertDerivative(U"d", 1, true));
    document.InsertString("x", true);
    document.InsertPower(true);
    document.InsertString("2", true);
    document.WaitTask(document.MoveCaretDown(false));
    document.WaitTask(document.MoveCaretDown(false));
    document.InsertString("x", true);
    document.WaitTask(document.MoveCaretRight(false));
    document.WaitTask(document.InsertEquation(ResultType::SYMBOLIC_REAL, true));
    document.WaitSolver();
    std::this_thread::sleep_for(600ms);
    ASSERT_TRUE(document.ToText() == U"derivative(pow(x,2),x)=2*x") << ToBasicString(document.ToText());
}

TEST_F(SolverSymbolicTest, indefinite_integral1)
{
    Start(600);

    document.InsertCode(false, true);
    document.WaitTask(document.InsertIndefiniteIntegral(true));
    document.InsertString("x", true);
    document.WaitTask(document.MoveCaretRight(false));
    document.WaitTask(document.InsertString("x", true));
    document.WaitTask(document.MoveCaretRight(false));
    document.WaitTask(document.InsertEquation(ResultType::SYMBOLIC_REAL, true));
    document.WaitSolver();
    ASSERT_TRUE(document.ToText() == U"indefinite_integral(x,x)=0.5*pow(x,2)") << ToBasicString(document.ToText());
}

TEST_F(SolverSymbolicTest, definite_integral1)
{
    Start(600);

    document.InsertCode(false, true);
    document.WaitTask(document.InsertDefiniteIntegral(true));
    document.InsertString("0", true);
    document.MoveCaretRight(false);
    document.MoveCaretRight(false);
    document.InsertString("1", true);
    document.MoveCaretRight(false);
    document.InsertString("x", true);
    document.InsertMultiply(true);
    document.InsertString("y", true);
    document.MoveCaretRight(false);
    document.WaitTask(document.InsertString("y", true));
    document.WaitTask(document.MoveCaretRight(false));
    document.WaitTask(document.InsertEquation(ResultType::SYMBOLIC_REAL, true));
    document.WaitSolver();
    ASSERT_TRUE(document.ToText() == U"definite_integral(0,1,x*y,y)=0.5*x") << ToBasicString(document.ToText());
}

TEST_F(SolverSymbolicTest, derivative1)
{
    Start(600);

    document.WaitTask(document.InsertDerivative(U"d", 1, true));
    document.InsertString("x", true);
    document.InsertPower(true);
    document.InsertString("2", true);
    document.WaitTask(document.MoveCaretDown(false));
    document.WaitTask(document.MoveCaretDown(false));
    document.InsertString("x", true);
    document.WaitTask(document.MoveCaretRight(false));
    document.WaitTask(document.InsertEquation(ResultType::SYMBOLIC_REAL, true));
    document.WaitSolver();
    ASSERT_TRUE(document.ToText() == U"derivative(pow(x,2),x)=2*x") << ToBasicString(document.ToText());
    ASSERT_TRUE(document.ToHtml() ==
        "<body>"
            "<p>"
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"
                    "<mrow>"
                        "<mrow>"
                            "<mfrac>"
                                "<mrow>"
                                    "<mi>d</mi>"
                                    "<msup>"
                                        "<mrow>"
                                            "<mi>x</mi>"
                                        "</mrow>"
                                        "<mrow>"
                                            "<mi>2</mi>"
                                        "</mrow>"
                                    "</msup>"
                                "</mrow>"
                                "<mrow>"
                                    "<mi>d</mi>"
                                    "<mi>x</mi>"
                                "</mrow>"
                            "</mfrac>"
                        "</mrow>"
                        "<mo>=</mo>"
                        "<mrow>"
                            "<mrow>"
                                "<mi>2</mi>"
                                "<mo>×</mo>"
                                "<mi>x</mi>"
                            "</mrow>"
                        "</mrow>"
                    "</mrow>"
                "</math>"
            "</p>"
        "</body>") << document.ToHtml();
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState({0, 0, 0, 0, 0, 0, 0, 1})) << document.GetEditorState().ToString();
}

TEST_F(SolverSymbolicTest, derivative_mixed_func)
{
    Start(600);

    //g(x,y) := x^2*sin(y)
    document.InsertCode(false, true);
    document.InsertString("g", true);
    document.InsertOpenRoundBracket(true);
    document.InsertString("x", true);
    document.InsertComma(true);
    document.InsertString("y", true);
    document.InsertCloseRoundBracket(true);
    document.InsertAssignment(true);
    document.InsertString("x", true);
    document.InsertPower(true);
    document.InsertString("2", true);
    document.WaitTask(document.MoveCaretRight(false));
    document.InsertMultiply(true);
    document.InsertString("sin", true);
    document.InsertOpenRoundBracket(true);
    document.InsertString("y", true);
    document.WaitTask(document.InsertCloseRoundBracket(true));
    document.WaitSolver();
    std::this_thread::sleep_for(600ms);

    document.WaitTask(document.MoveCaretRight(false));
    document.InsertParagraph(true);

    //d^2 g(x,y) / d x d y, result type is explicitly REAL
    CreateDerivativeDivision(2, U"g(x,y)", std::vector<std::u32string>{U"x", U"y"});
    document.WaitTask(document.InsertEquation(ResultType::AUTO, true));
    document.WaitSolver();
    std::this_thread::sleep_for(600ms);
    ASSERT_TRUE(document.ToText() == U"g(x,y)=pow(x,2)*sin(y)\nderivative(derivative(g(x,y),y),x)=2*x*cos(y)") << ToBasicString(document.ToText());
}

TEST_F(SolverSymbolicTest, derivative_pow_symbolic_base1)
{
    Start(600);

    document.InsertCode(false, true);
    InsertExpression(U"derivative(pow(a,x),x)");
    document.WaitTask(document.InsertEquation(ResultType::SYMBOLIC_REAL, true));
    document.WaitSolver();
    ASSERT_TRUE(document.ToText() == U"derivative(pow(a,x),x)=log(a)*pow(a,x)") << ToBasicString(document.ToText());
}

TEST_F(SolverSymbolicTest, derivative_mixed_func_real)
{
    Start(600);

    //g(x,y) = pow(x,2)*sin(y)
    document.InsertCode(false, true);
    document.InsertString("g", true);
    document.InsertOpenRoundBracket(true);
    document.InsertString("x", true);
    document.InsertComma(true);
    document.InsertString("y", true);
    document.InsertCloseRoundBracket(true);
    document.InsertAssignment(true);
    document.InsertString("x", true);
    document.InsertPower(true);
    document.InsertString("2", true);
    document.WaitTask(document.MoveCaretRight(false));
    document.InsertMultiply(true);
    document.InsertString("sin", true);
    document.InsertOpenRoundBracket(true);
    document.InsertString("y", true);
    document.WaitTask(document.InsertCloseRoundBracket(true));
    document.WaitSolver();
    std::this_thread::sleep_for(600ms);

    document.WaitTask(document.MoveCaretRight(false));
    document.InsertParagraph(true);

    //d^2 g(x,y) / d x d y with explicit REAL result type
    CreateDerivativeDivision(2, U"g(x,y)", std::vector<std::u32string>{U"x", U"y"});
    document.WaitTask(document.InsertEquation(ResultType::SYMBOLIC_REAL, true));
    document.WaitSolver();
    std::this_thread::sleep_for(600ms);
    ASSERT_TRUE(document.ToText() == U"g(x,y)=pow(x,2)*sin(y)\nderivative(derivative(g(x,y),y),x)=2*x*cos(y)") << ToBasicString(document.ToText());
}

//A symbolic result below the nesting cap is fully structured into Power elements
TEST_F(SolverSymbolicTest, parse1)
{
    Start(600);

    document.WaitTask(document.InsertCode(false, true));
    auto parent = document.FindParent(document.caret->GetCaretState().id, ElementType::CODE_ROW);
    ASSERT_TRUE(parent != nullptr);

    SymbolicRealResult row(parent.get());
    row.AddSymbolicElements("pow(pow(pow(x,2),2),2)");
    ASSERT_TRUE(ToBasicString(row.ToText()) == "pow(pow(pow(x,2),2),2)") << ToBasicString(row.ToText());
    ASSERT_TRUE(CountElements(&row, ElementType::POWER) == 3) << CountElements(&row, ElementType::POWER);
    ASSERT_TRUE(CountElements(&row, ElementType::CODE_STRING, U"pow") == 0) << CountElements(&row, ElementType::CODE_STRING, U"pow");
}

//pow(...) nesting beyond the cap degrades to flat text instead of unbounded recursion
TEST_F(SolverSymbolicTest, parse2)
{
    Start(600);

    document.WaitTask(document.InsertCode(false, true));
    auto parent = document.FindParent(document.caret->GetCaretState().id, ElementType::CODE_ROW);
    ASSERT_TRUE(parent != nullptr);

    std::string expr;
    for (int i = 0; i < ResultRow::max_symbolic_depth + 5; ++i)
        expr += "pow(";
    expr += "x";
    for (int i = 0; i < ResultRow::max_symbolic_depth + 5; ++i)
        expr += ",2)";

    SymbolicRealResult row(parent.get());
    row.AddSymbolicElements(expr);
    ASSERT_TRUE(ToBasicString(row.ToText()) == expr) << ToBasicString(row.ToText());
    ASSERT_TRUE(CountElements(&row, ElementType::POWER) == ResultRow::max_symbolic_depth) << CountElements(&row, ElementType::POWER);
    ASSERT_TRUE(CountElements(&row, ElementType::CODE_STRING, U"pow") == 5) << CountElements(&row, ElementType::CODE_STRING, U"pow");
}

//an extremely deep symbolic result parses without a stack overflow
TEST_F(SolverSymbolicTest, parse3)
{
    Start(600);

    document.WaitTask(document.InsertCode(false, true));
    auto parent = document.FindParent(document.caret->GetCaretState().id, ElementType::CODE_ROW);
    ASSERT_TRUE(parent != nullptr);

    //10x the cap; the depth of the created element tree stays at the cap regardless of the input nesting
    std::string expr;
    for (int i = 0; i < 10 * ResultRow::max_symbolic_depth; ++i)
        expr += "pow(";
    expr += "x";
    for (int i = 0; i < 10 * ResultRow::max_symbolic_depth; ++i)
        expr += ",2)";

    SymbolicRealResult row(parent.get());
    row.AddSymbolicElements(expr);
    ASSERT_TRUE(ToBasicString(row.ToText()) == expr) << ToBasicString(row.ToText()).substr(0, 100);
    ASSERT_TRUE(CountElements(&row, ElementType::POWER) == ResultRow::max_symbolic_depth) << CountElements(&row, ElementType::POWER);
}

//A deeply nested result json is rejected by the depth guard instead of recursing to a stack overflow
TEST_F(SolverSymbolicTest, parse_json1)
{
    Start(600);

    document.WaitTask(document.InsertCode(false, true));
    auto parent = document.FindParent(document.caret->GetCaretState().id, ElementType::CODE_ROW);
    ASSERT_TRUE(parent != nullptr);

    std::string type = std::to_string((int)ElementType::CODE_ROW);
    std::string json = "{\"elements\":[";
    for (int i = 0; i < Document::max_from_json_depth + 50; ++i)
        json += "{\"type\":" + type + ",\"elements\":[";
    json += "{\"type\":" + type + "}";
    for (int i = 0; i < Document::max_from_json_depth + 50; ++i)
        json += "]}";
    json += "]}";

    SymbolicRealResult row(parent.get());
    ASSERT_FALSE(row.AddJsonElements(json));
}

//A shallow result json of the same shape still parses
TEST_F(SolverSymbolicTest, parse_json2)
{
    Start(600);

    document.WaitTask(document.InsertCode(false, true));
    auto parent = document.FindParent(document.caret->GetCaretState().id, ElementType::CODE_ROW);
    ASSERT_TRUE(parent != nullptr);

    std::string type = std::to_string((int)ElementType::CODE_ROW);
    std::string json = "{\"elements\":[{\"type\":" + type + ",\"elements\":[{\"type\":" + type + ",\"elements\":[{\"type\":" + type + "}]}]}]}";

    SymbolicRealResult row(parent.get());
    ASSERT_TRUE(row.AddJsonElements(json));
    ASSERT_TRUE(CountElements(&row, ElementType::CODE_ROW) == 3) << CountElements(&row, ElementType::CODE_ROW);
}

//The base of a power in a solved result sits exactly on the baseline of the left part - CodeColumn::Remake must
//account for the child's top offset (its top margin), not pass the raw child baseline to the containing row
TEST_F(SolverSymbolicTest, pow_baseline1)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertString("b", true);
    document.InsertMultiply(true);
    document.InsertString("b", true);
    document.WaitTask(document.InsertEquation(ResultType::AUTO, true));
    document.WaitSolver();
    std::this_thread::sleep_for(600ms);
    ASSERT_TRUE(document.ToText() == U"b*b=pow(b,2)") << ToBasicString(document.ToText());

    //collect the absolute rects of every 'b' string: the two in the left part and the power base in the result
    std::vector<Rect> bottoms;
    std::function<void(const Element*)> collect =
        [&](const Element* el)
        {
            if (el->type == ElementType::CODE_STRING && el->ToText() == U"b" && el->elements->Count() > 0)
            {
                Rect r = el->GetAbsoluteRect();
                bottoms.push_back(r);
            }
            if (el->type == ElementType::CODE_STRING)
                return;
            for (int i = 0; i < el->elements->Count(); ++i)
                collect(el->elements->Get(i).get());
        };
    collect(document.GetElement(ElementId{0}).get());
    ASSERT_TRUE(bottoms.size() == 3) << bottoms.size();

    //the bottom edges of all 'b' glyphs share one baseline
    for (size_t i = 1; i < bottoms.size(); ++i)
    {
        ASSERT_TRUE(bottoms[i].GetBottom() == bottoms[0].GetBottom()) <<
            "b[" << i << "] bottom " << bottoms[i].GetBottom() << " != b[0] bottom " << bottoms[0].GetBottom();
        ASSERT_TRUE(bottoms[i].top == bottoms[0].top) <<
            "b[" << i << "] top " << bottoms[i].top << " != b[0] top " << bottoms[0].top;
    }
}

//A symbolic real loop result: for(i=1,i<=10,i=i+1,(u=u+i)) sums 1..10 exactly
TEST_F(SolverSymbolicTest, for1)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertString("u", true);
    document.InsertAssignment(true);
    document.InsertString("0", true);
    document.WaitSolver();
    document.MoveCaretRight(false);
    document.InsertParagraph(true);
    OpenForLoopComparison(U"i", U"1", &Document::InsertLessEqual, U"10");
    document.InsertString("u", true);
    document.InsertAssignment(true);
    document.InsertString("u", true);
    document.InsertPlus(true);
    document.InsertString("i", true);
    CloseForLoop();
    document.WaitTask(document.InsertEquation(ResultType::SYMBOLIC_REAL, true));
    document.WaitSolver();
    std::this_thread::sleep_for(2s);
    ASSERT_TRUE(document.ToText() == U"u=0\nfor(i=1,i⩽10,i=i+1,(u=u+i))=55") << ToBasicString(document.ToText());
}

//A symbolic rational loop result: for(i=1,i<=4,i=i+1,(u=u+1/i)) sums the harmonic series 1..4 exactly
TEST_F(SolverSymbolicTest, for2)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertString("u", true);
    document.InsertAssignment(true);
    document.InsertString("0", true);
    document.WaitSolver();
    document.MoveCaretRight(false);
    document.InsertParagraph(true);
    OpenForLoopComparison(U"i", U"1", &Document::InsertLessEqual, U"4");
    document.InsertString("u", true);
    document.InsertAssignment(true);
    document.InsertString("u", true);
    document.InsertPlus(true);
    document.InsertString("1", true);
    document.InsertDivision(true);
    document.InsertString("i", true);
    document.MoveCaretRight(false); //leave the denominator into the containing row
    CloseForLoop();
    document.WaitTask(document.InsertEquation(ResultType::SYMBOLIC_RATIONAL, true));
    document.WaitSolver();
    std::this_thread::sleep_for(2s);
    ASSERT_TRUE(document.ToText() == U"u=0\nfor(i=1,i⩽4,i=i+1,(u=u+(1)/(i)))=(25)/(12)") << ToBasicString(document.ToText());
}

//A symbolic complex loop result: the counter is k, i stays the imaginary unit, for(k=1,k<=3,k=k+1,(u=u+k*i)) returns 6i
TEST_F(SolverSymbolicTest, for3)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertString("u", true);
    document.InsertAssignment(true);
    document.InsertString("0", true);
    document.WaitSolver();
    document.MoveCaretRight(false);
    document.InsertParagraph(true);
    OpenForLoopComparison(U"k", U"1", &Document::InsertLessEqual, U"3");
    document.InsertString("u", true);
    document.InsertAssignment(true);
    document.InsertString("u", true);
    document.InsertPlus(true);
    document.InsertString("k", true);
    document.InsertMultiply(true);
    document.InsertString("i", true);
    CloseForLoop();
    document.WaitTask(document.InsertEquation(ResultType::SYMBOLIC_COMPLEX, true));
    document.WaitSolver();
    std::this_thread::sleep_for(2s);
    ASSERT_TRUE(document.ToText() == U"u=0\nfor(k=1,k⩽3,k=k+1,(u=u+k*i))=6*i") << ToBasicString(document.ToText());
}

//A symbolic real conditional result: if(1<2, (u=u+1, u*10), (u*100)) accumulates into a branch-local u
TEST_F(SolverSymbolicTest, if1)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertString("u", true);
    document.InsertAssignment(true);
    document.InsertString("0", true);
    document.WaitSolver();
    document.MoveCaretRight(false);
    document.InsertParagraph(true);
    OpenIfComparison(U"1", &Document::InsertLess, U"2");
    document.InsertString("u", true);
    document.InsertAssignment(true);
    document.InsertString("u", true);
    document.InsertPlus(true);
    document.InsertString("1", true);
    document.InsertComma(true);
    document.InsertString("u", true);
    document.InsertMultiply(true);
    document.InsertString("10", true);
    NextIfBranch();
    document.InsertString("u", true);
    document.InsertMultiply(true);
    document.InsertString("100", true);
    CloseIf();
    document.WaitTask(document.InsertEquation(ResultType::SYMBOLIC_REAL, true));
    document.WaitSolver();
    std::this_thread::sleep_for(2s);
    ASSERT_TRUE(document.ToText() == U"u=0\nif(1<2,(u=u+1,u*10),(u*100))=10") << ToBasicString(document.ToText());
}

//A symbolic rational conditional result: fractions stay exact, if(2>1, (1/2, 2/3), (3/4, 4/5)) returns 2/3
TEST_F(SolverSymbolicTest, if2)
{
    Start(600);

    document.InsertCode(false, true);
    OpenIfComparison(U"2", &Document::InsertGreater, U"1");
    document.InsertString("1", true);
    document.InsertDivision(true);
    document.InsertString("2", true);
    document.MoveCaretRight(false); //leave the denominator into the containing row
    document.InsertComma(true);
    document.InsertString("2", true);
    document.InsertDivision(true);
    document.InsertString("3", true);
    document.MoveCaretRight(false); //leave the denominator into the containing row
    NextIfBranch();
    document.InsertString("3", true);
    document.InsertDivision(true);
    document.InsertString("4", true);
    document.MoveCaretRight(false); //leave the denominator into the containing row
    document.InsertComma(true);
    document.InsertString("4", true);
    document.InsertDivision(true);
    document.InsertString("5", true);
    document.MoveCaretRight(false); //leave the denominator into the containing row
    CloseIf();
    document.WaitTask(document.InsertEquation(ResultType::SYMBOLIC_RATIONAL, true));
    document.WaitSolver();
    std::this_thread::sleep_for(2s);
    ASSERT_TRUE(document.ToText() == U"if(2>1,((1)/(2),(2)/(3)),((3)/(4),(4)/(5)))=(2)/(3)") << ToBasicString(document.ToText());
}

//A symbolic complex conditional result: i stays the imaginary unit, if(1<2, (u=u+2*i, u), (0)) returns 2i
TEST_F(SolverSymbolicTest, if3)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertString("u", true);
    document.InsertAssignment(true);
    document.InsertString("0", true);
    document.WaitSolver();
    document.MoveCaretRight(false);
    document.InsertParagraph(true);
    OpenIfComparison(U"1", &Document::InsertLess, U"2");
    document.InsertString("u", true);
    document.InsertAssignment(true);
    document.InsertString("u", true);
    document.InsertPlus(true);
    document.InsertString("2", true);
    document.InsertMultiply(true);
    document.InsertString("i", true);
    document.InsertComma(true);
    document.InsertString("u", true);
    NextIfBranch();
    document.InsertString("0", true);
    CloseIf();
    document.WaitTask(document.InsertEquation(ResultType::SYMBOLIC_COMPLEX, true));
    document.WaitSolver();
    std::this_thread::sleep_for(2s);
    ASSERT_TRUE(document.ToText() == U"u=0\nif(1<2,(u=u+2*i,u),(0))=2*i") << ToBasicString(document.ToText());
}

//The module brackets of an unknown symbol fall through AUTO to the symbolic result: the absolute value
TEST_F(SolverSymbolicTest, module1)
{
    Start(600);

    document.InsertCode(false, true);
    document.WaitTask(document.InsertModuleBrackets(true));
    document.InsertString("x", true);
    document.MoveCaretEnd(false);
    document.WaitTask(document.InsertEquation(yutovo_solver::ResultType::AUTO, true));
    document.WaitSolver();
    std::this_thread::sleep_for(2s);
    ASSERT_TRUE(document.ToText() == U"|x|=abs(x)") << ToBasicString(document.ToText());
}

}
