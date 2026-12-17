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

//A new system holds one empty row
TEST_F(FormulaTest, system1)
{
    Start(600);

    document.InsertCode(false, true);
    document.WaitTask(document.InsertSystem(true));
    ASSERT_TRUE(document.ToText() == U"{}") << ToBasicString(document.ToText());
}

//The rows of a system hold equations, Enter adds a row like the functions of a graph
TEST_F(FormulaTest, system2)
{
    Start(600);

    document.InsertCode(false, true);
    document.WaitTask(document.InsertSystem(true));
    document.WaitTask(document.InsertString(U"x", true));
    document.WaitTask(document.InsertPlus(true));
    document.WaitTask(document.InsertString(U"y", true));
    document.WaitTask(document.InsertEqual(true));
    document.WaitTask(document.InsertString(U"5", true));
    ASSERT_TRUE(document.ToText() == U"{x+y=5}") << ToBasicString(document.ToText());

    document.WaitTask(document.InsertParagraph(true));
    document.WaitTask(document.InsertString(U"x", true));
    document.WaitTask(document.InsertMinus(true));
    document.WaitTask(document.InsertString(U"y", true));
    document.WaitTask(document.InsertEqual(true));
    document.WaitTask(document.InsertString(U"1", true));
    ASSERT_TRUE(document.ToText() == U"{x+y=5,x-y=1}") << ToBasicString(document.ToText());
}

//The caret moves between the rows of a system like between the functions of a graph
TEST_F(FormulaTest, system3)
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
    ASSERT_TRUE(document.ToText() == U"{x+y=5,x}") << ToBasicString(document.ToText());

    document.MoveCaretUp(false);
    document.WaitTask(document.InsertString(U"2", true));
    //the caret lands at the start of the row, the typed number becomes an implicit multiplication
    ASSERT_TRUE(document.ToText() == U"{2x+y=5,x}") << ToBasicString(document.ToText());

    document.MoveCaretDown(false);
    document.WaitTask(document.InsertMinus(true));
    ASSERT_TRUE(document.ToText() == U"{2x+y=5,x-}") << ToBasicString(document.ToText());
}

//The system serializes to Json and back
TEST_F(FormulaTest, system4)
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

    std::string json;
    document.WaitTask(document.SaveJson(json, 1, true));
    document.WaitTask(document.LoadJson(json, 0));
    ASSERT_TRUE(document.ToText() == U"{x+y=5,x-y=1}") << ToBasicString(document.ToText());
}

//Undo removes the last edit inside the system, redo returns it
TEST_F(FormulaTest, system5)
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
    ASSERT_TRUE(document.ToText() == U"{x+y=5,x-y=1}") << ToBasicString(document.ToText());

    document.Undo();
    document.WaitUndo();
    std::this_thread::sleep_for(200ms);
    ASSERT_TRUE(document.ToText() == U"{x+y=5,x-y=}") << ToBasicString(document.ToText());

    document.Redo();
    document.WaitRedo();
    std::this_thread::sleep_for(200ms);
    ASSERT_TRUE(document.ToText() == U"{x+y=5,x-y=1}") << ToBasicString(document.ToText());
}

//The brace is a glyph whose line box stays inside the element rect, its ink covers the rows,
//and the rows are centered on the ink center of the brace - the system baseline; the rows of a system
//have no frame of the block, the brace is their frame
TEST_F(FormulaTest, system6)
{
    Start(600);

    //a glyph line box covering the requested height, like the real fonts return it from GetSymbolSize
    ON_CALL(window_mock, GetSymbolSize).WillByDefault(
        [](const char32_t symbol, const int height, const std::string& family_name, Size& size, int& baseline)
        {
            size.Set(std::max(2, height / 3), height);
            baseline = height * 4 / 5;
            return height;
        });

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

    Element* system = document.FindParent(document.GetEditorState().caret_state.id, ElementType::SYSTEM).get();
    Element* shape = document.GetElement(GetChild(system->id, 0)).get();
    Element* block = document.GetElement(GetChild(system->id, 1)).get();
    //the whole line box of the brace sits inside the element rect, from its very top
    ASSERT_TRUE(shape->rect.top == 0) << shape->rect.top;
    ASSERT_TRUE(shape->rect.height > 0) << shape->rect.height;
    ASSERT_TRUE(shape->rect.GetBottom() <= system->rect.height) << shape->rect.GetBottom() << " " << system->rect.height;
    //the rows sit inside the element rect too, right of the brace
    ASSERT_TRUE(block->rect.left >= shape->rect.GetRight()) << block->rect.left << " " << shape->rect.GetRight();
    ASSERT_TRUE(block->rect.top >= 0 && block->rect.GetBottom() <= system->rect.height)
        << block->rect.top << " " << block->rect.GetBottom() << " " << system->rect.height;
    ASSERT_TRUE(block->rect.GetRight() <= system->rect.width) << block->rect.GetRight() << " " << system->rect.width;
    //the brace ink (spans ~[height/6, height] of the line box) covers the rows
    ASSERT_TRUE(shape->rect.height / 6 <= block->rect.top) << shape->rect.height / 6 << " " << block->rect.top;
    ASSERT_TRUE(shape->rect.height >= block->rect.GetBottom()) << shape->rect.height << " " << block->rect.GetBottom();
    //the rows are centered on the ink center of the brace - it is the system baseline
    ASSERT_TRUE(block->rect.top + block->rect.height / 2 == shape->rect.height * 7 / 12)
        << block->rect.top << " " << block->rect.height << " " << shape->rect.height;
    ASSERT_TRUE(system->baseline == shape->rect.height * 7 / 12) << system->baseline << " " << shape->rect.height;
}

}
