/* -*- C++ -*-
 * Cppcheck - A tool for static C/C++ code analysis
 * Copyright (C) 2007-2024 Cppcheck team.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef forwardanalyzerH
#define forwardanalyzerH

#include "analyzer.h"
#include "valueptr.h"

#include <array>
#include <vector>

class ErrorLogger;
class Settings;
class Token;
class TokenList;

Analyzer::Result valueFlowGenericForward(Token* start,
                                         const Token* end,
                                         const ValuePtr<Analyzer>& a,
                                         const TokenList& tokenList,
                                         ErrorLogger& errorLogger,
                                         const Settings& settings);

Analyzer::Result valueFlowGenericForward(Token* start, const ValuePtr<Analyzer>& a, const TokenList& tokenList, ErrorLogger& errorLogger, const Settings& settings);

/**
 * Walk from an if, while or for statement with the values that follow from its condition, each
 * with its own analyzer. The values of one side are walked through their own block and on after
 * the statement. Before that the other block is walked with a value of its side, without writing
 * values, for what it does to them.
 * @param condTok the part of the condition of the statement that the values come from
 * @param thenValues the values that hold in the block that is entered when the condition is true
 * @param elseValues the values that hold on the path that does not enter it
 * @return what the walk for the values of the other side found in the then block [0] and in the
 *         else block [1]
 */
std::array<Analyzer::Result, 2> valueFlowGenericForwardCondition(Token* condTok,
                                                                 const Token* end,
                                                                 std::vector<ValuePtr<Analyzer>> thenValues,
                                                                 std::vector<ValuePtr<Analyzer>> elseValues,
                                                                 const TokenList& tokenList,
                                                                 ErrorLogger& errorLogger,
                                                                 const Settings& settings);

#endif
