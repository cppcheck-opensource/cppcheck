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

class ErrorLogger;
class Settings;
class Token;
class TokenList;
template<class T> class ValuePtr;

Analyzer::Result valueFlowGenericForward(Token* start,
                                         const Token* end,
                                         const ValuePtr<Analyzer>& a,
                                         const TokenList& tokenList,
                                         ErrorLogger& errorLogger,
                                         const Settings& settings);

Analyzer::Result valueFlowGenericForward(Token* start, const ValuePtr<Analyzer>& a, const TokenList& tokenList, ErrorLogger& errorLogger, const Settings& settings);

/**
 * Walk from an if, while or for statement with a value that holds in one of its blocks only.
 * @param tok the if, while or for token
 * @param condTok the part of the condition that the value comes from
 * @param inThen the value holds in the block that is entered when the condition is true.
 *        Otherwise on the path that does not enter it.
 * @param other a value that holds in the other block, if there is one
 * @return what the walk of the other block found
 */
Analyzer::Result valueFlowGenericForwardCondition(Token* tok,
                                                  const Token* condTok,
                                                  const Token* end,
                                                  const ValuePtr<Analyzer>& a,
                                                  bool inThen,
                                                  const ValuePtr<Analyzer>& other,
                                                  const TokenList& tokenList,
                                                  ErrorLogger& errorLogger,
                                                  const Settings& settings);

#endif
