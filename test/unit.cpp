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
using namespace yutovo_solver;
using namespace std::chrono_literals;

//Insert a user unit definition
TEST_F(UnitTest, unit1)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertString("d_m", true);
    document.InsertUnit(true);
    document.WaitTask(document.InsertString("0.1m", true));
    document.WaitSolver();
    std::this_thread::sleep_for(600ms);
    ASSERT_TRUE(document.ToHtml() == 
        "<body>"\
            "<p>"\
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"\
                    "<mrow>"\
                        "<mrow>"\
                            "<mi>d_m</mi>"\
                        "</mrow>"\
                        "<mo>~</mo>"\
                        "<mrow>"\
                            "<mi>0.1m</mi>"\
                        "</mrow>"\
                    "</mrow>"\
                "</math>"\
            "</p>"\
        "</body>") << 
        document.ToHtml();
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState({0, 0, 0, 0, 0, 0, 0, 2, 0, 4})) << document.GetEditorState().ToString();

    document.Undo();
    document.WaitUndo();
    document.Undo();
    document.WaitUndo();
    std::this_thread::sleep_for(600ms);
    ASSERT_TRUE(document.ToHtml() == 
        "<body>"\
            "<p>"\
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"\
                    "<mrow>"\
                        "<mi>d_m</mi>"\
                    "</mrow>"\
                "</math>"\
            "</p>"\
        "</body>") << 
        document.ToHtml();
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState({0, 0, 0, 0, 0, 0, 0, 3})) << document.GetEditorState().ToString();

    document.Redo();
    document.WaitRedo();
    document.Redo();
    document.WaitRedo();
    ASSERT_TRUE(document.ToHtml() == 
        "<body>"\
            "<p>"\
                "<math xmlns='http://www.w3.org/1998/Math/MathML'>"\
                    "<mrow>"\
                        "<mrow>"\
                            "<mi>d_m</mi>"\
                        "</mrow>"\
                        "<mo>~</mo>"\
                        "<mrow>"\
                            "<mi>0.1m</mi>"\
                        "</mrow>"\
                    "</mrow>"\
                "</math>"\
            "</p>"\
        "</body>") << 
        document.ToHtml();
    ASSERT_TRUE(document.GetEditorState() == MakeEditorState({0, 0, 0, 0, 0, 0, 0, 2, 0, 4})) << document.GetEditorState().ToString();
}

//Use a user unit definition
TEST_F(UnitTest, unit2)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertString("d_m", true);
    document.InsertUnit(true);
    document.WaitTask(document.InsertString("10m", true));
    document.WaitSolver();
    std::this_thread::sleep_for(600ms);

    document.WaitTask(document.MoveCaretRight(false));
    document.InsertParagraph(true);
    document.InsertString("d_m", true);
    document.WaitTask(document.InsertEquation(ResultType::AUTO, true));
    document.WaitSolver();
    std::this_thread::sleep_for(600ms);
    ASSERT_TRUE(document.ToText() == 
        U"d_m~10m\n"\
        U"d_m=1.d_m"
        ) << ToBasicString(document.ToText());
}

//Change unit definition
TEST_F(UnitTest, unit3)
{
    Start(600);

    document.InsertCode(false, true);
    document.InsertString("d_m", true);
    document.InsertUnit(true);
    document.WaitTask(document.InsertString("10m", true));
    document.WaitSolver();
#ifdef _WIN32
    std::this_thread::sleep_for(2s);
#else
    std::this_thread::sleep_for(600ms);
#endif

    document.WaitTask(document.MoveCaretRight(false));
    document.InsertParagraph(true);
    document.InsertString("10m", true);
    document.WaitTask(document.InsertEquation(ResultType::AUTO, true));
    document.WaitSolver();
#ifdef _WIN32
    std::this_thread::sleep_for(2s);
#else
    std::this_thread::sleep_for(600ms);
#endif
    ASSERT_TRUE(document.ToText() == 
        U"d_m~10m\n"\
        U"10m=1.d_m"
        ) << ToBasicString(document.ToText());
    
    document.MoveCaretUp(false);
    document.MoveCaretEnd(false);
    document.MoveCaretLeft(false);
    document.WaitTask(document.MoveCaretLeft(false));
    document.WaitTask(document.DeleteElements(true, true));
    document.WaitSolver();
#ifdef _WIN32
    std::this_thread::sleep_for(2s);
#else
    std::this_thread::sleep_for(600ms);
#endif
    ASSERT_TRUE(document.ToText() == 
        U"d_m~1m\n"\
        U"10m=10.m"
        ) << ToBasicString(document.ToText());
}

//Built-in units must be registered under the German locale (international identifiers)
TEST_F(UnitTest, unit4)
{
    Start(600);

    document.WaitTask(document.SetLocale(yutovo_calculator::Language::German, true));

    document.InsertCode(false, true);
    document.WaitTask(document.InsertString("10m", true));
    document.WaitTask(document.InsertEquation(ResultType::AUTO, true));
    document.WaitSolver();
    std::this_thread::sleep_for(600ms);
    ASSERT_TRUE(document.ToText() ==
        U"10m=10.m"
        ) << ToBasicString(document.ToText());

    //a Russian identifier is unknown under the German locale (real result type)
    document.InsertParagraph(true);
    document.InsertCode(false, true);
    document.WaitTask(document.InsertString("10м", true));
    document.WaitTask(document.InsertEquation(ResultType::REAL, true));
    document.WaitSolver();
    std::this_thread::sleep_for(600ms);
    ASSERT_TRUE(document.ToText() ==
        U"10m=10.m\n"\
        U"10м=Unknown identifier"
        ) << ToBasicString(document.ToText());
}

//Built-in units must be registered under the French locale (international identifiers)
TEST_F(UnitTest, unit5)
{
    Start(600);

    document.WaitTask(document.SetLocale(yutovo_calculator::Language::French, true));

    document.InsertCode(false, true);
    document.WaitTask(document.InsertString("10m", true));
    document.WaitTask(document.InsertEquation(ResultType::AUTO, true));
    document.WaitSolver();
    std::this_thread::sleep_for(600ms);
    ASSERT_TRUE(document.ToText() ==
        U"10m=10.m"
        ) << ToBasicString(document.ToText());

    //a Russian identifier is unknown under the French locale (real result type)
    document.InsertParagraph(true);
    document.InsertCode(false, true);
    document.WaitTask(document.InsertString("10м", true));
    document.WaitTask(document.InsertEquation(ResultType::REAL, true));
    document.WaitSolver();
    std::this_thread::sleep_for(600ms);
    ASSERT_TRUE(document.ToText() ==
        U"10m=10.m\n"\
        U"10м=Unknown identifier"
        ) << ToBasicString(document.ToText());
}

//Built-in units must be registered under the Italian locale (international identifiers)
TEST_F(UnitTest, unit6)
{
    Start(600);

    document.WaitTask(document.SetLocale(yutovo_calculator::Language::Italian, true));

    document.InsertCode(false, true);
    document.WaitTask(document.InsertString("10m", true));
    document.WaitTask(document.InsertEquation(ResultType::AUTO, true));
    document.WaitSolver();
    std::this_thread::sleep_for(600ms);
    ASSERT_TRUE(document.ToText() ==
        U"10m=10.m"
        ) << ToBasicString(document.ToText());

    //a Russian identifier is unknown under the Italian locale (real result type)
    document.InsertParagraph(true);
    document.InsertCode(false, true);
    document.WaitTask(document.InsertString("10м", true));
    document.WaitTask(document.InsertEquation(ResultType::REAL, true));
    document.WaitSolver();
    std::this_thread::sleep_for(600ms);
    ASSERT_TRUE(document.ToText() ==
        U"10m=10.m\n"\
        U"10м=Unknown identifier"
        ) << ToBasicString(document.ToText());
}

//Built-in units must be registered under the Dutch locale (international identifiers)
TEST_F(UnitTest, unit7)
{
    Start(600);

    document.WaitTask(document.SetLocale(yutovo_calculator::Language::Dutch, true));

    document.InsertCode(false, true);
    document.WaitTask(document.InsertString("10m", true));
    document.WaitTask(document.InsertEquation(ResultType::AUTO, true));
    document.WaitSolver();
    std::this_thread::sleep_for(600ms);
    ASSERT_TRUE(document.ToText() ==
        U"10m=10.m"
        ) << ToBasicString(document.ToText());

    //a Russian identifier is unknown under the Dutch locale (real result type)
    document.InsertParagraph(true);
    document.InsertCode(false, true);
    document.WaitTask(document.InsertString("10м", true));
    document.WaitTask(document.InsertEquation(ResultType::REAL, true));
    document.WaitSolver();
    std::this_thread::sleep_for(600ms);
    ASSERT_TRUE(document.ToText() ==
        U"10m=10.m\n"\
        U"10м=Unknown identifier"
        ) << ToBasicString(document.ToText());
}

}
