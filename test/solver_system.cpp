/*
 * Yutovo Editor
 * Copyright (C) 2022-2026 Yutovo developers. All rights reserved.
 * This file is a part of the Yutovo project
 * SPDX-License-Identifier: GPL-3.0-only
 */

#include <gtest/gtest.h>
#include "mock.h"

namespace yutovo_test
{

using namespace yutovo;
using namespace std::chrono_literals;

//An equation row of the document is solved by the query row of its variable
TEST_F(SolverAutoTest, equation1)
{
    Start(600);

    document.InsertCode(false, true);
    document.WaitTask(document.InsertString(U"x", true));
    document.WaitTask(document.InsertPower(true));
    document.WaitTask(document.InsertString(U"2", true));
    document.WaitTask(document.MoveCaretRight(false)); //leave the power
    document.WaitTask(document.InsertEqual(true));
    document.WaitTask(document.InsertString(U"4", true));
    //the equation's reply and the re-solve of the dependent rows move the caret, let them finish first
    document.WaitSolver();
    std::this_thread::sleep_for(1s);
    document.MoveCaretRight(false); //leave the comparison
    ASSERT_TRUE(document.ToText() == U"pow(x,2)=4") << ToBasicString(document.ToText());

    document.WaitTask(document.InsertParagraph(true));
    document.InsertCode(false, true);
    document.WaitTask(document.InsertString(U"x", true));
    document.WaitTask(document.InsertEquation(ResultType::AUTO, true));
    document.WaitSolver();
    std::this_thread::sleep_for(2s);
    ASSERT_TRUE(document.ToText() == U"pow(x,2)=4\nx=(2,-2)") << ToBasicString(document.ToText());
}

//The equal comparison keeps its checking meaning when the equation element follows it
TEST_F(SolverAutoTest, equation_comparison1)
{
    Start(600);

    document.InsertCode(false, true);
    document.WaitTask(document.InsertString(U"5", true));
    document.WaitTask(document.InsertEqual(true));
    document.WaitTask(document.InsertString(U"5", true));
    document.WaitTask(document.MoveCaretRight(false)); //leave the comparison

    document.WaitTask(document.InsertEquation(ResultType::AUTO, true));
    document.WaitSolver();
    std::this_thread::sleep_for(2s);
    ASSERT_TRUE(document.ToText() == U"5=5=1.") << ToBasicString(document.ToText());
}

//A system of equations is solved by the query rows of its variables
TEST_F(SolverAutoTest, system1)
{
    Start(600);

    document.InsertCode(false, true);
    document.WaitTask(document.InsertSystem(true));
    document.WaitTask(document.InsertString(U"x", true));
    document.WaitTask(document.InsertPlus(true));
    document.WaitTask(document.InsertString(U"y", true));
    document.WaitTask(document.InsertEqual(true));
    document.WaitTask(document.InsertString(U"5", true));
    document.WaitTask(document.InsertParagraph(true));
    document.WaitTask(document.InsertString(U"x", true));
    document.WaitTask(document.InsertMinus(true));
    document.WaitTask(document.InsertString(U"y", true));
    document.WaitTask(document.InsertEqual(true));
    document.WaitTask(document.InsertString(U"1", true));
    //the system's reply and the re-solve of the dependent rows move the caret, let them finish first
    document.WaitSolver();
    std::this_thread::sleep_for(1s);
    document.WaitTask(document.MoveCaretRight(false)); //leave the last equation of the system
    document.WaitTask(document.MoveCaretRight(false)); //leave the system to the end of its row
    ASSERT_TRUE(document.ToText() == U"{x+y=5,x-y=1}") << ToBasicString(document.ToText());

    document.WaitTask(document.InsertParagraph(true));
    document.InsertCode(false, true);
    document.WaitTask(document.InsertString(U"x", true));
    document.WaitTask(document.InsertEquation(ResultType::AUTO, true));
    document.WaitSolver();
    std::this_thread::sleep_for(2s);
    ASSERT_TRUE(document.ToText() == U"{x+y=5,x-y=1}\nx=3") << ToBasicString(document.ToText());

    document.MoveCaretRight(false);
    document.WaitTask(document.InsertParagraph(true));
    document.InsertCode(false, true);
    document.WaitTask(document.InsertString(U"y", true));
    document.WaitTask(document.InsertEquation(ResultType::AUTO, true));
    document.WaitSolver();
    std::this_thread::sleep_for(2s);
    ASSERT_TRUE(document.ToText() == U"{x+y=5,x-y=1}\nx=3\ny=2") << ToBasicString(document.ToText());
}

//Editing the equation's right part re-solves the query row of its variable
TEST_F(SolverAutoTest, equation_edit1)
{
    Start(600);

    document.InsertCode(false, true);
    document.WaitTask(document.InsertString(U"x", true));
    document.WaitTask(document.InsertPower(true));
    document.WaitTask(document.InsertString(U"2", true));
    document.WaitTask(document.MoveCaretRight(false)); //leave the power
    document.WaitTask(document.InsertEqual(true));
    document.WaitTask(document.InsertString(U"4", true));
    document.WaitSolver();
    std::this_thread::sleep_for(1s);
    document.WaitTask(document.MoveCaretRight(false)); //leave the comparison
    document.WaitTask(document.InsertParagraph(true));
    document.InsertCode(false, true);
    document.WaitTask(document.InsertString(U"x", true));
    document.WaitTask(document.InsertEquation(ResultType::AUTO, true));
    document.WaitSolver();
    std::this_thread::sleep_for(2s);
    ASSERT_TRUE(document.ToText() == U"pow(x,2)=4\nx=(2,-2)") << ToBasicString(document.ToText());

    //change the equation's right part: 4 -> 9 - the caret walks from the power base through the exponent to the right part
    document.WaitTask(document.MoveCaretUp(false));
    for (int step = 0; step < 9; ++step)
        document.WaitTask(document.MoveCaretRight(false));
    document.WaitTask(document.DeleteElements(true, true));
    document.WaitTask(document.InsertString(U"9", true));
    document.WaitSolver();
    std::this_thread::sleep_for(2s);
    ASSERT_TRUE(document.ToText() == U"pow(x,2)=9\nx=(3,-3)") << ToBasicString(document.ToText());
}

//An incomplete equation withdraws its constraint, the query row of the variable errors
TEST_F(SolverAutoTest, equation_withdraw1)
{
    Start(600);

    document.InsertCode(false, true);
    document.WaitTask(document.InsertString(U"x", true));
    document.WaitTask(document.InsertPower(true));
    document.WaitTask(document.InsertString(U"2", true));
    document.WaitTask(document.MoveCaretRight(false)); //leave the power
    document.WaitTask(document.InsertEqual(true));
    document.WaitTask(document.InsertString(U"4", true));
    document.WaitSolver();
    std::this_thread::sleep_for(1s);
    document.WaitTask(document.MoveCaretRight(false)); //leave the comparison
    document.WaitTask(document.InsertParagraph(true));
    document.InsertCode(false, true);
    document.WaitTask(document.InsertString(U"x", true));
    document.WaitTask(document.InsertEquation(ResultType::AUTO, true));
    document.WaitSolver();
    std::this_thread::sleep_for(2s);
    ASSERT_TRUE(document.ToText() == U"pow(x,2)=4\nx=(2,-2)") << ToBasicString(document.ToText());

    //erase the right part: the comparison is incomplete, its constraint is withdrawn
    document.WaitTask(document.MoveCaretUp(false));
    for (int step = 0; step < 9; ++step)
        document.WaitTask(document.MoveCaretRight(false));
    document.WaitTask(document.DeleteElements(true, true));
    document.WaitSolver();
    std::this_thread::sleep_for(2s);
    //the withdrawn equation leaves the free identifier, the query echoes it
    ASSERT_TRUE(document.ToText() == U"pow(x,2)=\nx=x") << ToBasicString(document.ToText());
}

//A later equation row redefines the variable, the query answers the latest statement only
TEST_F(SolverAutoTest, equation_two_rows1)
{
    Start(600);

    document.InsertCode(false, true);
    document.WaitTask(document.InsertString(U"x", true));
    document.WaitTask(document.InsertPower(true));
    document.WaitTask(document.InsertString(U"2", true));
    document.WaitTask(document.MoveCaretRight(false)); //leave the power
    document.WaitTask(document.InsertMinus(true));
    document.WaitTask(document.InsertString(U"2", true));
    document.WaitTask(document.InsertMultiply(true));
    document.WaitTask(document.InsertString(U"x", true));
    document.WaitTask(document.InsertPlus(true));
    document.WaitTask(document.InsertString(U"1", true));
    document.WaitTask(document.InsertEqual(true));
    document.WaitTask(document.InsertString(U"0", true));
    document.WaitSolver();
    std::this_thread::sleep_for(1s);
    document.WaitTask(document.MoveCaretRight(false)); //leave the comparison
    document.WaitTask(document.InsertParagraph(true));
    document.InsertCode(false, true);
    document.WaitTask(document.InsertString(U"x", true));
    document.WaitTask(document.InsertPower(true));
    document.WaitTask(document.InsertString(U"3", true));
    document.WaitTask(document.MoveCaretRight(false)); //leave the power
    document.WaitTask(document.InsertMinus(true));
    document.WaitTask(document.InsertString(U"2", true));
    document.WaitTask(document.InsertMultiply(true));
    document.WaitTask(document.InsertString(U"x", true));
    document.WaitTask(document.InsertPower(true));
    document.WaitTask(document.InsertString(U"2", true));
    document.WaitTask(document.MoveCaretRight(false)); //leave the power
    document.WaitTask(document.InsertPlus(true));
    document.WaitTask(document.InsertString(U"x", true));
    document.WaitTask(document.InsertEqual(true));
    document.WaitTask(document.InsertString(U"0", true));
    document.WaitSolver();
    std::this_thread::sleep_for(1s);
    document.WaitTask(document.MoveCaretRight(false)); //leave the comparison
    document.WaitTask(document.InsertParagraph(true));
    document.InsertCode(false, true);
    document.WaitTask(document.InsertString(U"x", true));
    document.WaitTask(document.InsertEquation(ResultType::AUTO, true));
    document.WaitSolver();
    std::this_thread::sleep_for(2s);
    //pow(x,3)-2*pow(x,2)+x=0 redefines the variable, its roots are 0 and 1
    ASSERT_TRUE(document.ToText() == U"pow(x,2)-2*x+1=0\npow(x,3)-2*pow(x,2)+x=0\nx=(0,1)")
        << ToBasicString(document.ToText());
}

//A system of equations with independent variables answers every variable by its own equations
TEST_F(SolverAutoTest, system_independent1)
{
    Start(600);

    document.InsertCode(false, true);
    document.WaitTask(document.InsertSystem(true));
    document.WaitTask(document.InsertString(U"x", true));
    document.WaitTask(document.InsertPower(true));
    document.WaitTask(document.InsertString(U"2", true));
    document.WaitTask(document.MoveCaretRight(false)); //leave the power
    document.WaitTask(document.InsertPlus(true));
    document.WaitTask(document.InsertString(U"x", true));
    document.WaitTask(document.InsertEqual(true));
    document.WaitTask(document.InsertString(U"2", true));
    document.WaitTask(document.InsertParagraph(true));
    document.WaitTask(document.InsertString(U"y", true));
    document.WaitTask(document.InsertPower(true));
    document.WaitTask(document.InsertString(U"2", true));
    document.WaitTask(document.MoveCaretRight(false)); //leave the power
    document.WaitTask(document.InsertMinus(true));
    document.WaitTask(document.InsertString(U"y", true));
    document.WaitTask(document.InsertEqual(true));
    document.WaitTask(document.InsertMinus(true));
    document.WaitTask(document.InsertString(U"2", true));
    document.WaitSolver();
    std::this_thread::sleep_for(1s);
    document.WaitTask(document.MoveCaretRight(false)); //leave the last equation of the system
    document.WaitTask(document.MoveCaretRight(false)); //leave the system to the end of its row
    document.WaitTask(document.InsertParagraph(true));
    document.InsertCode(false, true);
    document.WaitTask(document.InsertString(U"x", true));
    document.WaitTask(document.InsertEquation(ResultType::AUTO, true));
    document.WaitSolver();
    std::this_thread::sleep_for(2s);
    //the equation of x answers on its own, without mixing the equation of y into it
    ASSERT_TRUE(document.ToText() == U"{pow(x,2)+x=2,pow(y,2)-y=-2}\nx=(1,-2)") << ToBasicString(document.ToText());
}

//An empty row of a system takes no part in it, the queries of the variables still answer
TEST_F(SolverAutoTest, system_empty_row1)
{
    Start(600);

    document.InsertCode(false, true);
    document.WaitTask(document.InsertSystem(true));
    document.WaitTask(document.InsertString(U"x", true));
    document.WaitTask(document.InsertPlus(true));
    document.WaitTask(document.InsertString(U"y", true));
    document.WaitTask(document.InsertEqual(true));
    document.WaitTask(document.InsertString(U"5", true));
    document.WaitTask(document.InsertParagraph(true));
    document.WaitTask(document.InsertString(U"x", true));
    document.WaitTask(document.InsertMinus(true));
    document.WaitTask(document.InsertString(U"y", true));
    document.WaitTask(document.InsertEqual(true));
    document.WaitTask(document.InsertString(U"1", true));
    //a trailing empty row stays in the system while editing
    document.WaitTask(document.InsertParagraph(true));
    document.WaitSolver();
    std::this_thread::sleep_for(1s);
    document.WaitTask(document.MoveCaretRight(false)); //leave the last equation of the system
    document.WaitTask(document.MoveCaretRight(false)); //leave the system to the end of its row
    document.WaitTask(document.InsertParagraph(true));
    document.InsertCode(false, true);
    document.WaitTask(document.InsertString(U"x", true));
    document.WaitTask(document.InsertEquation(ResultType::AUTO, true));
    document.WaitSolver();
    std::this_thread::sleep_for(2s);
    ASSERT_TRUE(document.ToText() == U"{x+y=5,x-y=1,}\nx=3") << ToBasicString(document.ToText());
}

//An inconsistent system has no roots even over the complex numbers, the query answers with the empty set
TEST_F(SolverAutoTest, system_inconsistent1)
{
    Start(600);

    document.InsertCode(false, true);
    document.WaitTask(document.InsertSystem(true));
    document.WaitTask(document.InsertString(U"x", true));
    document.WaitTask(document.InsertPower(true));
    document.WaitTask(document.InsertString(U"2", true));
    document.WaitTask(document.MoveCaretRight(false)); //leave the power
    document.WaitTask(document.InsertPlus(true));
    document.WaitTask(document.InsertString(U"x", true));
    document.WaitTask(document.InsertEqual(true));
    document.WaitTask(document.InsertString(U"2", true));
    document.WaitTask(document.InsertParagraph(true));
    document.WaitTask(document.InsertString(U"x", true));
    document.WaitTask(document.InsertPower(true));
    document.WaitTask(document.InsertString(U"2", true));
    document.WaitTask(document.MoveCaretRight(false)); //leave the power
    document.WaitTask(document.InsertMinus(true));
    document.WaitTask(document.InsertString(U"x", true));
    document.WaitTask(document.InsertEqual(true));
    document.WaitTask(document.InsertMinus(true));
    document.WaitTask(document.InsertString(U"2", true));
    document.WaitSolver();
    std::this_thread::sleep_for(1s);
    document.WaitTask(document.MoveCaretRight(false)); //leave the last equation of the system
    document.WaitTask(document.MoveCaretRight(false)); //leave the system to the end of its row
    document.WaitTask(document.InsertParagraph(true));
    document.InsertCode(false, true);
    document.WaitTask(document.InsertString(U"x", true));
    document.WaitTask(document.InsertEquation(ResultType::AUTO, true));
    document.WaitSolver();
    std::this_thread::sleep_for(2s);
    //the empty set of the roots shows as an empty vector
    ASSERT_TRUE(document.ToText() == U"{pow(x,2)+x=2,pow(x,2)-x=-2}\nx=()") << ToBasicString(document.ToText());
}

//A system with fractional coefficients answers with exact symbolic roots
TEST_F(SolverAutoTest, system_fractional1)
{
    Start(600);

    document.InsertCode(false, true);
    document.WaitTask(document.InsertSystem(true));
    document.WaitTask(document.InsertString(U"34", true));
    document.WaitTask(document.InsertString(U"x", true));
    document.WaitTask(document.InsertPlus(true));
    document.WaitTask(document.InsertString(U"x", true));
    document.WaitTask(document.InsertEqual(true));
    document.WaitTask(document.InsertString(U"20", true));
    document.WaitTask(document.InsertParagraph(true));
    document.WaitTask(document.InsertString(U"y", true));
    document.WaitTask(document.InsertPower(true));
    document.WaitTask(document.InsertString(U"2", true));
    document.WaitTask(document.MoveCaretRight(false)); //leave the power
    document.WaitTask(document.InsertPlus(true));
    document.WaitTask(document.InsertString(U"y", true));
    document.WaitTask(document.InsertDivision(true)); //the caret is in the denominator
    document.WaitTask(document.InsertString(U"2", true));
    document.WaitTask(document.MoveCaretRight(false)); //leave the division
    document.WaitTask(document.InsertEqual(true));
    document.WaitTask(document.InsertString(U"2", true));
    document.WaitTask(document.InsertDivision(true)); //the caret is in the denominator
    document.WaitTask(document.InsertString(U"3", true));
    document.WaitTask(document.MoveCaretRight(false)); //leave the division
    document.WaitSolver();
    std::this_thread::sleep_for(1s);
    document.WaitTask(document.MoveCaretRight(false)); //leave the last equation of the system
    document.WaitTask(document.MoveCaretRight(false)); //leave the system to the end of its row
    document.WaitTask(document.InsertParagraph(true));
    document.InsertCode(false, true);
    document.WaitTask(document.InsertString(U"y", true));
    document.WaitTask(document.InsertEquation(ResultType::AUTO, true));
    document.WaitSolver();
    std::this_thread::sleep_for(2s);
    //the roots come as numeric real values
    ASSERT_TRUE(document.ToText() == U"{34x+x=20,pow(y,2)+(y)/(2)=(2)/(3)}\ny=(0.604,-1.104)") << ToBasicString(document.ToText());

    document.MoveCaretRight(false);
    document.WaitTask(document.InsertParagraph(true));
    document.InsertCode(false, true);
    document.WaitTask(document.InsertString(U"x", true));
    document.WaitTask(document.InsertEquation(ResultType::AUTO, true));
    document.WaitSolver();
    std::this_thread::sleep_for(2s);
    ASSERT_TRUE(document.ToText() ==
        U"{34x+x=20,pow(y,2)+(y)/(2)=(2)/(3)}\n"
        U"y=(0.604,-1.104)\n"
        U"x=0.571") << ToBasicString(document.ToText());
}

}
