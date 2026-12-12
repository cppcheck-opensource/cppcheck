/*
 * Cppcheck - A tool for static C/C++ code analysis
 * Copyright (C) 2007-2026 Cppcheck team.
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

#include "checkcondition.h"
#include "errortypes.h"
#include "fixture.h"
#include "helpers.h"
#include "platform.h"
#include "settings.h"

#include <cstddef>
#include <string>

class TestCondition : public TestFixture {
public:
    TestCondition() : TestFixture("TestCondition") {}

private:
    const Settings settings0 = settingsBuilder().library("qt.cfg").library("std.cfg").severity(Severity::style).severity(Severity::warning).build();
    /*const*/ Settings settings1 = settingsBuilder().severity(Severity::style).severity(Severity::warning).build();
    const Settings settings2 = settingsBuilder(settings0).severity(Severity::performance).certainty(Certainty::inconclusive).build();

    void run() override {
        const char cfg[] = "<?xml version=\"1.0\"?>\n"
                           "<def>\n"
                           "  <function name=\"bar\"> <pure/> </function>\n"
                           "</def>";
        settings1 = settingsBuilder(settings1).libraryxml(cfg).build();

        mNewTemplate = true;
        TEST_CASE(assignAndCompare);   // assignment and comparison don't match
        TEST_CASE(mismatchingBitAnd);  // overlapping bitmasks
        TEST_CASE(comparison);         // CheckCondition::comparison test cases
        TEST_CASE(unsignedArithmeticNoWrap);
        TEST_CASE(multicompare);       // mismatching comparisons
        TEST_CASE(overlappingElseIfCondition);  // overlapping conditions in if and else-if
        TEST_CASE(oppositeElseIfCondition); // opposite conditions in if and else-if

        TEST_CASE(checkBadBitmaskCheck);

        TEST_CASE(incorrectLogicOperator1);
        TEST_CASE(incorrectLogicOperator2);
        TEST_CASE(incorrectLogicOperator3);
        TEST_CASE(incorrectLogicOperator4);
        TEST_CASE(incorrectLogicOperator5); // complex expressions
        TEST_CASE(incorrectLogicOperator6); // char literals
        TEST_CASE(incorrectLogicOperator7); // opposite expressions: (expr || !expr)
        TEST_CASE(incorrectLogicOperator8); // !
        TEST_CASE(incorrectLogicOperator9);
        TEST_CASE(incorrectLogicOperator10); // enum
        TEST_CASE(incorrectLogicOperator11);
        TEST_CASE(incorrectLogicOperator12);
        TEST_CASE(incorrectLogicOperator13);
        TEST_CASE(incorrectLogicOperator14);
        TEST_CASE(incorrectLogicOperator15);
        TEST_CASE(incorrectLogicOperator16); // #10070
        TEST_CASE(incorrectLogicOperator17);
        TEST_CASE(incorrectLogicOperator18); // #12282
        TEST_CASE(incorrectLogicOperatorBadCharLiteral);
        TEST_CASE(secondAlwaysTrueFalseWhenFirstTrueError);
        TEST_CASE(incorrectLogicOp_condSwapping);
        TEST_CASE(testBug5895);
        TEST_CASE(testBug5309);

        TEST_CASE(modulo);

        TEST_CASE(oppositeInnerCondition);
        TEST_CASE(oppositeInnerConditionPointers);
        TEST_CASE(oppositeInnerConditionClass);
        TEST_CASE(oppositeInnerConditionUndeclaredVariable);
        TEST_CASE(oppositeInnerConditionAlias);
        TEST_CASE(oppositeInnerCondition2);
        TEST_CASE(oppositeInnerCondition3);
        TEST_CASE(oppositeInnerConditionAnd);
        TEST_CASE(oppositeInnerConditionOr);
        TEST_CASE(oppositeInnerConditionEmpty);
        TEST_CASE(oppositeInnerConditionFollowVar);
        TEST_CASE(oppositeInnerConditionLambda);

        TEST_CASE(identicalInnerCondition);

        TEST_CASE(identicalConditionAfterEarlyExit);
        TEST_CASE(innerConditionModified);

        TEST_CASE(overlappingInnerCondition);

        TEST_CASE(clarifyCondition1);     // if (a = b() < 0)
        TEST_CASE(clarifyCondition2);     // if (a & b == c)
        TEST_CASE(clarifyCondition3);     // if (! a & b)
        TEST_CASE(clarifyCondition4);     // ticket #3110
        TEST_CASE(clarifyCondition5);     // #3609 CWinTraits<WS_CHILD|WS_VISIBLE>..
        TEST_CASE(clarifyCondition6);     // #3818
        TEST_CASE(clarifyCondition7);
        TEST_CASE(clarifyCondition8);

        TEST_CASE(alwaysTrue);
        TEST_CASE(alwaysTrueSymbolic);
        TEST_CASE(alwaysTrueInfer);
        TEST_CASE(alwaysTrueContainer);
        TEST_CASE(alwaysTrueLoop);
        TEST_CASE(alwaysTrueTryCatch);
        TEST_CASE(alwaysTrueSideEffect);
        TEST_CASE(alwaysTruePremiumMisra);
        TEST_CASE(multiConditionAlwaysTrue);
        TEST_CASE(duplicateCondition);

        TEST_CASE(checkInvalidTestForOverflow);
        TEST_CASE(checkConditionIsAlwaysTrueOrFalseInsideIfWhile);
        TEST_CASE(alwaysTrueFalseInLogicalOperators);
        TEST_CASE(pointerAdditionResultNotNull);
        TEST_CASE(duplicateConditionalAssign);

        TEST_CASE(checkAssignmentInCondition);
        TEST_CASE(compareOutOfTypeRange);
        TEST_CASE(sizelessPodtypeConversions);
        TEST_CASE(conditionInferenceProvenance);
        TEST_CASE(knownConditionCast); // #9976
        TEST_CASE(knownConditionIncrementLoop); // #9808
        TEST_CASE(knownConditionAfterBailout); // #12526
        TEST_CASE(knownConditionIncDecOperator);
        TEST_CASE(knownConditionFloating);
        TEST_CASE(knownConditionRecordedComparison);
        TEST_CASE(knownConditionLogicalOperandWithUnsignedPodType);
        TEST_CASE(knownConditionUnrelatedAssumptionNote);
    }

    struct CheckOptions
    {
        bool cpp = true;
    };

#define check(...) check_(__FILE__, __LINE__, __VA_ARGS__)
    template<size_t size>
    void check_(const char* file, int line, const char (&code)[size], const CheckOptions& options = make_default_obj()) {
        check_(file, line, code, settings0, options.cpp);
    }

    template<size_t size>
    void check_(const char* file, int line, const char (&code)[size], const Settings& settings, bool cpp = true) {
        SimpleTokenizer2 tokenizer(settings, *this, code, cpp ? "test.cpp" : "test.c");

        // Tokenizer..
        ASSERT_LOC(tokenizer.simplifyTokens1(""), file, line);

        CheckCondition check;
        runChecks(check, tokenizer, *this);
    }

#define checkP(...) checkP_(__FILE__, __LINE__, __VA_ARGS__)
    template<size_t size>
    void checkP_(const char* file, int line, const char (&code)[size])
    {
        SimpleTokenizer2 tokenizer(settings2, *this, code, "test.cpp");

        // Tokenizer..
        ASSERT_LOC(tokenizer.simplifyTokens1(""), file, line);

        CheckCondition check;
        runChecks(check, tokenizer, *this);
    }

    void assignAndCompare() {
        // &
        check("void foo(int x)\n"
              "{\n"
              "    int y = x & 4;\n"
              "    if (y == 3);\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:11] -> [test.cpp:4:8]: (style) Mismatching assignment and comparison, comparison 'y==3' is always false. [assignIfError]\n", errout_str());

        check("void foo(int x)\n"
              "{\n"
              "    int y = x & 4;\n"
              "    if (y != 3);\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:11] -> [test.cpp:4:8]: (style) Mismatching assignment and comparison, comparison 'y!=3' is always true. [assignIfError]\n", errout_str());

        // |
        check("void foo(int x) {\n"
              "    int y = x | 0x14;\n"
              "    if (y == 0x710);\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:11] -> [test.cpp:3:8]: (style) Mismatching assignment and comparison, comparison 'y==0x710' is always false. [assignIfError]\n", errout_str());

        check("void foo(int x) {\n"
              "    int y = x | 0x14;\n"
              "    if (y == 0x71f);\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // various simple assignments
        check("void foo(int x) {\n"
              "    int y = (x+1) | 1;\n"
              "    if (y == 2);\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:11] -> [test.cpp:3:8]: (style) Mismatching assignment and comparison, comparison 'y==2' is always false. [assignIfError]\n", errout_str());

        check("void foo() {\n"
              "    int y = 1 | x();\n"
              "    if (y == 2);\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:11] -> [test.cpp:3:8]: (style) Mismatching assignment and comparison, comparison 'y==2' is always false. [assignIfError]\n", errout_str());

        // multiple conditions
        check("void foo(int x) {\n"
              "    int y = x & 4;\n"
              "    if ((y == 3) && (z == 1));\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:11] -> [test.cpp:3:9]: (style) Mismatching assignment and comparison, comparison 'y==3' is always false. [assignIfError]\n", errout_str());

        check("void foo(int x) {\n"
              "    int y = x & 4;\n"
              "    if ((x==123) || ((y == 3) && (z == 1)));\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:11] -> [test.cpp:3:22]: (style) Mismatching assignment and comparison, comparison 'y==3' is always false. [assignIfError]\n", errout_str());

        check("void f(int x) {\n"
              "    int y = x & 7;\n"
              "    if (setvalue(&y) && y != 8);\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // recursive checking into scopes
        check("void f(int x) {\n"
              "    int y = x & 7;\n"
              "    if (z) y=0;\n"
              "    else { if (y==8); }\n" // always false
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:11] -> [test.cpp:4:15]: (style) Mismatching assignment and comparison, comparison 'y==8' is always false. [assignIfError]\n", errout_str());

        // while
        check("void f(int x) {\n"
              "    int y = x & 7;\n"
              "    while (y==8);\n" // local variable => always false
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:11] -> [test.cpp:3:11]: (style) Mismatching assignment and comparison, comparison 'y==8' is always false. [assignIfError]\n", errout_str());

        check("void f(int x) {\n"
              "    extern int y; y = x & 7;\n"
              "    while (y==8);\n" // non-local variable => no error
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int x) {\n"
              "    int a = 100;\n"
              "    while (x) {\n"
              "        int y = 16 | a;\n"
              "        while (y != 0) y--;\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void g(int x);\n"
              "void f(int x) {\n"
              "    int a = 100;\n"
              "    while (x) {\n"
              "        int y = 16 | a;\n"
              "        while (y != 0) g(y);\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS(
            "[test.cpp:5:15] -> [test.cpp:6:15]: (style) Mismatching assignment and comparison, comparison 'y!=0' is always true. [assignIfError]\n",
            errout_str());

        check("void g(int &x);\n"
              "void f(int x) {\n"
              "    int a = 100;\n"
              "    while (x) {\n"
              "        int y = 16 | a;\n"
              "        while (y != 0) g(y);\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // calling function
        check("void f(int x) {\n"
              "    int y = x & 7;\n"
              "    do_something();\n"
              "    if (y==8);\n" // local variable => always false
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:11] -> [test.cpp:4:8]: (style) Mismatching assignment and comparison, comparison 'y==8' is always false. [assignIfError]\n", errout_str());

        check("void f(int x) {\n"
              "    int y = x & 7;\n"
              "    do_something(&y);\n" // passing variable => no error
              "    if (y==8);\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void do_something(int);\n"
              "void f(int x) {\n"
              "    int y = x & 7;\n"
              "    do_something(y);\n"
              "    if (y==8);\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:11] -> [test.cpp:5:8]: (style) Mismatching assignment and comparison, comparison 'y==8' is always false. [assignIfError]\n", errout_str());

        check("void f(int x) {\n"
              "    extern int y; y = x & 7;\n"
              "    do_something();\n"
              "    if (y==8);\n" // non-local variable => no error
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #4434 : false positive: ?:
        check("void f(int x) {\n"
              "    x = x & 1;\n"
              "    x = x & 1 ? 1 : -1;\n"
              "    if(x != -1) { }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #4735
        check("void f() {\n"
              "    int x = *(char*)&0x12345678;\n"
              "    if (x==18) { }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // bailout: no variable info
        check("void foo(int x) {\n"
              "    y = 2 | x;\n"  // y not declared => no error
              "    if(y == 1) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // bailout: negative number
        check("void foo(int x) {\n"
              "    int y = -2 | x;\n" // negative number => no error
              "    if (y==1) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // bailout: pass variable to function
        check("void foo(int x) {\n"
              "    int y = 2 | x;\n"
              "    bar(&y);\n"  // pass variable to function => no error
              "    if (y==1) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // no crash on unary operator& (#5643)
        // #11610
        check("SdrObject* ApplyGraphicToObject() {\n"
              "    if (&rHitObject) {}\n"
              "    else if (rHitObject.IsClosedObj() && !&rHitObject) { }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:9]: (style) Condition '&rHitObject' is always true [knownConditionTrueFalse]\n"
                      "[test.cpp:3:42]: (style) Condition '!&rHitObject' is always false [knownConditionTrueFalse]\n",
                      errout_str());

        // #5695: increment
        check("void f(int a0, int n) {\n"
              "  int c = a0 & 3;\n"
              "  for (int a = 0; a < n; a++) {\n"
              "    c++;\n"
              "    if (c == 4)\n"
              "      c  = 0;\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int a) {\n" // #6662
              "  int x = a & 1;\n"
              "  while (x <= 4) {\n"
              "    if (x != 5) {}\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:9] -> [test.cpp:4:8]: (style) Mismatching assignment and comparison, comparison 'x!=5' is always true. [assignIfError]\n", errout_str());

        check("void f(int a) {\n" // #6662
              "  int x = a & 1;\n"
              "  while ((x += 4) < 10) {\n"
              "    if (x != 5) {}\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f() {\n"
              "    int x = 100;\n"
              "    while (x) {\n"
              "        g(x);\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void g(int x);\n"
              "void f() {\n"
              "    int x = 100;\n"
              "    while (x) {\n"
              "        g(x);\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:4:12]: (style) Condition 'x' is always true [knownConditionTrueFalse]\n", errout_str());

        check("void g(int & x);\n"
              "void f() {\n"
              "    int x = 100;\n"
              "    while (x) {\n"
              "        g(x);\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

    }

    void mismatchingBitAnd() {
        check("void f(int a) {\n"
              "    int b = a & 0xf0;\n"
              "    b &= 1;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:11] -> [test.cpp:3:5]: (style) Mismatching bitmasks. Result is always 0 (X = Y & 0xf0; Z = X & 0x1; => Z=0). [mismatchingBitAnd]\n", errout_str());

        check("void f(int a) {\n"
              "    int b = a & 0xf0;\n"
              "    int c = b & 1;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:11] -> [test.cpp:3:9]: (style) Mismatching bitmasks. Result is always 0 (X = Y & 0xf0; Z = X & 0x1; => Z=0). [mismatchingBitAnd]\n", errout_str());

        check("void f(int a) {\n"
              "    int b = a;"
              "    switch (x) {\n"
              "    case 1: b &= 1; break;\n"
              "    case 2: b &= 2; break;\n"
              "    };\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
    }

    void comparison() {
        // CheckCondition::comparison test cases
        // '=='
        check("void f(int a) {\n assert( (a & 0x07) == 8U );\n}\n");
        ASSERT_EQUALS("[test.cpp:2:13]: (style) Expression '(X & 0x7) == 0x8' is always false. [comparisonError]\n",errout_str());
        check("void f(int a) {\n assert( (a & b & 4 & c ) == 3 );\n}\n");
        ASSERT_EQUALS("[test.cpp:2:21]: (style) Expression '(X & 0x4) == 0x3' is always false. [comparisonError]\n", errout_str());
        check("void f(int a) {\n assert( (a | 0x07) == 8U );\n}\n");
        ASSERT_EQUALS("[test.cpp:2:13]: (style) Expression '(X | 0x7) == 0x8' is always false. [comparisonError]\n",errout_str());
        check("void f(int a) {\n assert( (a & 0x07) == 7U );\n}\n");
        ASSERT_EQUALS("", errout_str());
        check("void f(int a) {\n assert( (a | 0x01) == -15 );\n}\n");
        ASSERT_EQUALS("", errout_str());
        // '!='
        check("void f(int a) {\n assert( (a & 0x07) != 8U );\n}\n");
        ASSERT_EQUALS("[test.cpp:2:13]: (style) Expression '(X & 0x7) != 0x8' is always true. [comparisonError]\n",errout_str());
        check("void f(int a) {\n assert( (a | 0x07) != 8U );\n}\n");
        ASSERT_EQUALS("[test.cpp:2:13]: (style) Expression '(X | 0x7) != 0x8' is always true. [comparisonError]\n",errout_str());
        check("void f(int a) {\n assert( (a & 0x07) != 7U );\n}\n");
        ASSERT_EQUALS("", errout_str());
        check("void f(int a) {\n assert( (a | 0x07) != 7U );\n}\n");
        ASSERT_EQUALS("", errout_str());
        // '>='
        check("void f(int a) {\n assert( (a & 0x07) >= 8U );\n}\n");
        ASSERT_EQUALS("[test.cpp:2:13]: (style) Expression '(X & 0x7) >= 0x8' is always false. [comparisonError]\n",errout_str());
        check("void f(unsigned int a) {\n assert( (a | 0x7) >= 7U );\n}\n");
        ASSERT_EQUALS("[test.cpp:2:13]: (style) Expression '(X | 0x7) >= 0x7' is always true. [comparisonError]\n",errout_str());
        check("void f(int a) {\n assert( (a & 0x07) >= 7U );\n}\n");
        ASSERT_EQUALS("",errout_str());
        check("void f(int a) {\n assert( (a | 0x07) >= 8U );\n}\n");
        ASSERT_EQUALS("",errout_str()); //correct for negative 'a'
        // '>'
        check("void f(int a) {\n assert( (a & 0x07) > 7U );\n}\n");
        ASSERT_EQUALS("[test.cpp:2:13]: (style) Expression '(X & 0x7) > 0x7' is always false. [comparisonError]\n",errout_str());
        check("void f(unsigned int a) {\n assert( (a | 0x7) > 6U );\n}\n");
        ASSERT_EQUALS("[test.cpp:2:13]: (style) Expression '(X | 0x7) > 0x6' is always true. [comparisonError]\n",errout_str());
        check("void f(int a) {\n assert( (a & 0x07) > 6U );\n}\n");
        ASSERT_EQUALS("",errout_str());
        check("void f(int a) {\n assert( (a | 0x07) > 7U );\n}\n");
        ASSERT_EQUALS("",errout_str()); //correct for negative 'a'
        // '<='
        check("void f(int a) {\n assert( (a & 0x07) <= 7U );\n}\n");
        ASSERT_EQUALS("[test.cpp:2:13]: (style) Expression '(X & 0x7) <= 0x7' is always true. [comparisonError]\n",errout_str());
        check("void f(unsigned int a) {\n assert( (a | 0x08) <= 7U );\n}\n");
        ASSERT_EQUALS("[test.cpp:2:13]: (style) Expression '(X | 0x8) <= 0x7' is always false. [comparisonError]\n",errout_str());
        check("void f(int a) {\n assert( (a & 0x07) <= 6U );\n}\n");
        ASSERT_EQUALS("",errout_str());
        check("void f(int a) {\n assert( (a | 0x08) <= 7U );\n}\n");
        ASSERT_EQUALS("",errout_str()); //correct for negative 'a'
        // '<'
        check("void f(int a) {\n assert( (a & 0x07) < 8U );\n}\n");
        ASSERT_EQUALS("[test.cpp:2:13]: (style) Expression '(X & 0x7) < 0x8' is always true. [comparisonError]\n",errout_str());
        check("void f(unsigned int a) {\n assert( (a | 0x07) < 7U );\n}\n");
        ASSERT_EQUALS("[test.cpp:2:13]: (style) Expression '(X | 0x7) < 0x7' is always false. [comparisonError]\n",errout_str());
        check("void f(int a) {\n assert( (a & 0x07) < 3U );\n}\n");
        ASSERT_EQUALS("",errout_str());
        check("void f(int a) {\n assert( (a | 0x07) < 7U );\n}\n");
        ASSERT_EQUALS("",errout_str()); //correct for negative 'a'

        check("void f(int i) {\n" // #11998
              "    if ((i & 0x100) == 0x200) {}\n"
              "    if (0x200 == (i & 0x100)) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:21] -> [test.cpp:3:15]: (style) The if condition is the same as the previous if condition [duplicateCondition]\n"
                      "[test.cpp:2:12]: (style) Expression '(X & 0x100) == 0x200' is always false. [comparisonError]\n"
                      "[test.cpp:3:21]: (style) Expression '(X & 0x100) == 0x200' is always false. [comparisonError]\n",
                      errout_str());

        checkP("#define MACRO1 (0x0010)\n" // #13222
               "#define MACRO2 (0x0020)\n"
               "#define MACRO_ALL (MACRO1 | MACRO2)\n"
               "void f() {\n"
               "    if (MACRO_ALL == 0) {}\n"
               "}\n");
        ASSERT_EQUALS("", errout_str());

        checkP("void f(int i, int j) {\n" // #13360
               "    int X = 0x10;\n"
               "    if ((i & 0xff00) == X) {}\n"
               "    if (X == (j & 0xff00)) {}\n"
               "}\n");
        ASSERT_EQUALS("[test.cpp:3:12]: (style) Expression '(X & 0xff00) == 0x10' is always false. [comparisonError]\n"
                      "[test.cpp:4:17]: (style) Expression '(X & 0xff00) == 0x10' is always false. [comparisonError]\n",
                      errout_str());
    }

#define checkPureFunction(...) checkPureFunction_(__FILE__, __LINE__, __VA_ARGS__)
    template<size_t size>
    void checkPureFunction_(const char* file, int line, const char (&code)[size]) {
        // Tokenize..
        SimpleTokenizer tokenizer(settings1, *this);
        ASSERT_LOC(tokenizer.tokenize(code), file, line);

        CheckCondition check;
        runChecks(check, tokenizer, *this);
    }

    void multicompare() {
        check("void foo(int x)\n"
              "{\n"
              "    if (x & 7);\n"
              "    else { if (x == 1); }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:4:18]: (style) Expression is always false because 'else if' condition matches previous condition at line 3. [multiCondition]\n", errout_str());

        check("void foo(int x)\n"
              "{\n"
              "    if (x & 7);\n"
              "    else { if (x & 1); }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:4:18]: (style) Expression is always false because 'else if' condition matches previous condition at line 3. [multiCondition]\n", errout_str());

        check("extern int bar() __attribute__((pure));\n"
              "void foo(int x)\n"
              "{\n"
              "    if ( bar() >1 && b) {}\n"
              "    else if (bar() >1 && b) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:5:23]: (style) Expression is always false because 'else if' condition matches previous condition at line 4. [multiCondition]\n", errout_str());

        checkPureFunction("extern int bar();\n"
                          "void foo(int x)\n"
                          "{\n"
                          "    if ( bar() >1 && b) {}\n"
                          "    else if (bar() >1 && b) {}\n"
                          "}\n");
        ASSERT_EQUALS("[test.cpp:5:23]: (style) Expression is always false because 'else if' condition matches previous condition at line 4. [multiCondition]\n", errout_str());

        // 7284
        check("void foo() {\n"
              "    if (a) {}\n"
              "    else if (!!a) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:14]: (style) Expression is always false because 'else if' condition matches previous condition at line 2. [multiCondition]\n", errout_str());

        // #11059
        check("int f();\n"
              "void g() {\n"
              "    int i = f();\n"
              "    if (i == 3) {}\n"
              "    else if ((i = f()) == 5) {}\n"
              "    else if (i == 3) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("int f();\n"
              "void g() {\n"
              "    int i = f();\n"
              "    if (i == 3) {}\n"
              "    else if ((i = f()) == 5) {}\n"
              "    else if (i != 3) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
    }

    void overlappingElseIfCondition() {
        check("void f(int a, int &b) {\n"
              "    if (a) { b = 1; }\n"
              "    else { if (a) { b = 2; } }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:16]: (style) Expression is always false because 'else if' condition matches previous condition at line 2. [multiCondition]\n", errout_str());

        check("void f(int a, int &b) {\n"
              "    if (a) { b = 1; }\n"
              "    else { if (a) { b = 2; } }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:16]: (style) Expression is always false because 'else if' condition matches previous condition at line 2. [multiCondition]\n", errout_str());

        check("void f(int a, int &b) {\n"
              "    if (a == 1) { b = 1; }\n"
              "    else { if (a == 2) { b = 2; }\n"
              "    else { if (a == 1) { b = 3; } } }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:4:18]: (style) Expression is always false because 'else if' condition matches previous condition at line 2. [multiCondition]\n", errout_str());

        check("void f(int a, int &b) {\n"
              "    if (a == 1) { b = 1; }\n"
              "    else { if (a == 2) { b = 2; }\n"
              "    else { if (a == 2) { b = 3; } } }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:4:18]: (style) Expression is always false because 'else if' condition matches previous condition at line 3. [multiCondition]\n", errout_str());

        check("void f(int a, int &b) {\n"
              "    if (a++) { b = 1; }\n"
              "    else { if (a++) { b = 2; }\n"
              "    else { if (a++) { b = 3; } } }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int a, int &b) {\n"
              "    if (!strtok(NULL, \" \")) { b = 1; }\n"
              "    else { if (!strtok(NULL, \" \")) { b = 2; } }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        {
            check("void f(Class &c) {\n"
                  "    if (c.dostuff() == 3) {}\n"
                  "    else { if (c.dostuff() == 3) {} }\n"
                  "}\n");
            ASSERT_EQUALS("", errout_str());

            check("void f(const Class &c) {\n"
                  "    if (c.dostuff() == 3) {}\n"
                  "    else { if (c.dostuff() == 3) {} }\n"
                  "}\n");
            ASSERT_EQUALS("[test.cpp:3:28]: (style) Expression is always false because 'else if' condition matches previous condition at line 2. [multiCondition]\n", errout_str());
        }

        check("void f(int a, int &b) {\n"
              "   x = x / 2;\n"
              "   if (x < 100) { b = 1; }\n"
              "   else { x = x / 2; if (x < 100) { b = 2; } }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int64_t i) {\n"
              "   if(i == 0x02e2000000 || i == 0xa0c6000000)\n"
              "       foo(i);\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // ticket 3689 ( avoid false positive )
        check("int fitInt(long long int nValue){\n"
              "    if( nValue < 0x7fffffffLL )\n"
              "    {\n"
              "        return 32;\n"
              "    }\n"
              "    if( nValue < 0x7fffffffffffLL )\n"
              "    {\n"
              "        return 48;\n"
              "    }\n"
              "    else {\n"
              "        if( nValue < 0x7fffffffffffffffLL )\n"
              "        {\n"
              "            return 64;\n"
              "        } else\n"
              "        {\n"
              "            return -1;\n"
              "        }\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(WIDGET *widget) {\n"
              "  if (dynamic_cast<BUTTON*>(widget)){}\n"
              "  else if (dynamic_cast<LABEL*>(widget)){}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("class B { virtual void v() {} };\n" // #11037
              "class D1 : public B {};\n"
              "class D2 : public B {};\n"
              "void f(const std::shared_ptr<B>&p) {\n"
              "    const auto d1 = dynamic_cast<D1*>(p.get());\n"
              "    const auto d2 = dynamic_cast<D2*>(p.get());\n"
              "    if (d1) {}\n"
              "    else if (d2) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int x) {\n" // #6482
              "  if (x & 1) {}\n"
              "  else if (x == 0) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int x) {\n"
              "  if (x & 15) {}\n"
              "  else if (x == 40) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:14]: (style) Expression is always false because 'else if' condition matches previous condition at line 2. [multiCondition]\n", errout_str());

        check("void f(int x) {\n"
              "  if (x == sizeof(double)) {}\n"
              "  else { if (x == sizeof(long double)) {} }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int x) {\n"
              "  if (x & 0x08) {}\n"
              "  else if (x & 0xF8) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int x) {\n"
              "  if (x & 0xF8) {}\n"
              "  else if (x & 0x08) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:14]: (style) Expression is always false because 'else if' condition matches previous condition at line 2. [multiCondition]\n", errout_str());

        check("void f(bool a, bool b) {\n"
              "   if(a && b){}\n"
              "   else if( !!b && !!a){}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:17]: (style) Expression is always false because 'else if' condition matches previous condition at line 2. [multiCondition]\n", errout_str());

        check("void f(bool a, bool b) {\n"
              "   if(a && b){}\n"
              "   else if( !!b && a){}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:17]: (style) Expression is always false because 'else if' condition matches previous condition at line 2. [multiCondition]\n", errout_str());

        check("void f(bool a, bool b) {\n"
              "   if(a && b){}\n"
              "   else if( b && !!a){}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:15]: (style) Expression is always false because 'else if' condition matches previous condition at line 2. [multiCondition]\n", errout_str());

        check("void f(bool a, bool b) {\n"
              "   if(a && b){}\n"
              "   else if( b && !(!a)){}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:15]: (style) Expression is always false because 'else if' condition matches previous condition at line 2. [multiCondition]\n", errout_str());

        check("void f(bool a, bool b) {\n"
              "   if(a && b){}\n"
              "   else if( !!b && !(!a)){}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:17]: (style) Expression is always false because 'else if' condition matches previous condition at line 2. [multiCondition]\n", errout_str());

        check("void f(bool a, bool b) {\n"
              "   if(a && b){}\n"
              "   else if( !!(b) && !!(a+b)){}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #8168
        check("enum MaskValues\n"
              "{\n"
              "    Value1 = 0x00000001,\n"
              "    Value2 = 0x00000002\n"
              "};\n"
              "void TestFunction(int value) {\n"
              "    if ( value & (int)Value1 ) {}\n"
              "    else if ( value & (int)Value2 ) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(size_t x) {\n"
              "    if (x == sizeof(int)) {}\n"
              "    else { if (x == sizeof(long)) {} }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(size_t x) {\n"
              "    if (x == sizeof(long)) {}\n"
              "    else { if (x == sizeof(long long)) {} }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
    }

    void oppositeElseIfCondition() {
        setMultiline();

        check("void f(int x) {\n"
              "    if (x) {}\n"
              "    else if (!x) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:14]: style: Expression is always true because 'else if' condition is opposite to previous condition at line 2. [multiCondition]\n"
                      "[test.cpp:2:9]: note: first condition\n"
                      "[test.cpp:3:14]: note: else if condition is opposite to first condition\n", errout_str());

        check("void f(int x) {\n"
              "    int y = x;\n"
              "    if (x) {}\n"
              "    else if (!y) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:4:14]: style: Expression is always true because 'else if' condition is opposite to previous condition at line 3. [multiCondition]\n"
                      "[test.cpp:2:13]: note: 'y' is assigned value 'x' here.\n"
                      "[test.cpp:3:9]: note: first condition\n"
                      "[test.cpp:4:14]: note: else if condition is opposite to first condition\n", errout_str());
    }

    void checkBadBitmaskCheck() {
        check("bool f(int x) {\n"
              "    bool b = x | 0x02;\n"
              "    return b;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:16]: (warning) Result of operator '|' is always true if one operand is non-zero. Did you intend to use '&'? [badBitmaskCheck]\n", errout_str());

        check("bool f(int x) {\n"
              "    bool b = 0x02 | x;\n"
              "    return b;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:19]: (warning) Result of operator '|' is always true if one operand is non-zero. Did you intend to use '&'? [badBitmaskCheck]\n", errout_str());

        check("int f(int x) {\n"
              "    int b = x | 0x02;\n"
              "    return b;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("bool f(int x) {\n"
              "    bool b = x & 0x02;\n"
              "    return b;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("bool f(int x) {\n"
              "    if(x | 0x02)\n"
              "        return b;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:10]: (warning) Result of operator '|' is always true if one operand is non-zero. Did you intend to use '&'? [badBitmaskCheck]\n", errout_str());

        check("bool f(int x) {\n"
              "    int y = 0x1;\n"
              "    if(b) y = 0;\n"
              "    if(x | y)\n"
              "        return b;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("bool f(int x) {\n"
              "    foo(a && (x | 0x02));\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:17]: (warning) Result of operator '|' is always true if one operand is non-zero. Did you intend to use '&'? [badBitmaskCheck]\n", errout_str());

        check("int f(int x) {\n"
              "    return (x | 0x02) ? 0 : 5;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:15]: (warning) Result of operator '|' is always true if one operand is non-zero. Did you intend to use '&'? [badBitmaskCheck]\n", errout_str());

        check("int f(int x) {\n"
              "    return x ? (x | 0x02) : 5;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("bool f(int x) {\n"
              "    return x | 0x02;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:14]: (warning) Result of operator '|' is always true if one operand is non-zero. Did you intend to use '&'? [badBitmaskCheck]\n", errout_str());

        check("bool f(int x) {\n"
              "  if (x) {\n"
              "    return x | 0x02;\n"
              "  }\n"
              "  return 0;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:14]: (warning) Result of operator '|' is always true if one operand is non-zero. Did you intend to use '&'? [badBitmaskCheck]\n", errout_str());

        check("const bool f(int x) {\n"
              "    return x | 0x02;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:14]: (warning) Result of operator '|' is always true if one operand is non-zero. Did you intend to use '&'? [badBitmaskCheck]\n", errout_str());

        check("struct F {\n"
              "  static const bool f(int x) {\n"
              "      return x | 0x02;\n"
              "  }\n"
              "};\n");
        ASSERT_EQUALS("[test.cpp:3:16]: (warning) Result of operator '|' is always true if one operand is non-zero. Did you intend to use '&'? [badBitmaskCheck]\n", errout_str());

        check("struct F {\n"
              "  typedef bool b_t;\n"
              "};\n"
              "F::b_t f(int x) {\n"
              "  return x | 0x02;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:5:12]: (warning) Result of operator '|' is always true if one operand is non-zero. Did you intend to use '&'? [badBitmaskCheck]\n", errout_str());

        check("int f(int x) {\n"
              "    return x | 0x02;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void create_rop_masks_4( rop_mask_bits *bits) {\n"
              "DWORD mask_offset;\n"
              "BYTE *and_bits = bits->and;\n"
              "rop_mask *rop_mask;\n"
              "and_bits[mask_offset] |= (rop_mask->and & 0x0f);\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(unsigned a, unsigned b) {\n"
              "  unsigned cmd1 = b & 0x0F;\n"
              "  if (cmd1 | a) {\n"
              "    if (b == 0x0C) {}\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int i) {\n" // #11082
              "    int j = 0;\n"
              "    if (i | j) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:11]: (style) Operator '|' with one operand equal to zero is redundant. [badBitmaskCheck]\n", errout_str());

        check("#define EIGHTTOIS(x) (((x) << 8) | (x))\n"
              "int f() {\n"
              "    return EIGHTTOIS(0);\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("#define O_RDONLY 0\n"
              "void f(const char* s, int* pFd) {\n"
              "    *pFd = open(s, O_RDONLY | O_BINARY, 0);\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // the condition 'length > 1' does not make length equal to 2, so 'length > 2' is not dead
        check("void f(int length, unsigned int& dst) {\n"
              "    unsigned int src2 = 0U;\n"
              "    if (length > 1) {\n"
              "        if (length > 2) {\n"
              "            src2 = 15U;\n"
              "        }\n"
              "    }\n"
              "    if (length >= 2) {\n"
              "        dst = ((0x80) | (src2 >> 2));\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("const int FEATURE_BITS = x |\n"
              "#if FOO_ENABLED\n"
              "    FEATURE_FOO |\n"
              "#endif\n"
              "#if BAR_ENABLED\n"
              "    FEATURE_BAR |\n"
              "#endif\n"
              "    0;\n");
        ASSERT_EQUALS("", errout_str());

        check("enum precedence { PC0, UNARY };\n"
              "int x = PC0   | UNARY;\n"
              "int y = UNARY | PC0;\n");
        ASSERT_EQUALS("", errout_str());

        check("#define MASK 0\n"
              "#define SHIFT 1\n"
              "int x = 1 | (MASK << SHIFT);\n");
        ASSERT_EQUALS("", errout_str());
    }


    void incorrectLogicOperator1() {
        check("void f(int x) {\n"
              "    if ((x != 1) || (x != 3))\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:18]: (warning) Logical disjunction always evaluates to true: x != 1 || x != 3. [incorrectLogicOperator]\n", errout_str());

        check("void f(int x) {\n"
              "    if (1 != x || 3 != x)\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:16]: (warning) Logical disjunction always evaluates to true: x != 1 || x != 3. [incorrectLogicOperator]\n", errout_str());

        check("void f(int x) {\n"
              "  if (x<0 && !x) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:11]: (warning) Logical conjunction always evaluates to false: x < 0 && !x. [incorrectLogicOperator]\n", errout_str());

        check("void f(int x) {\n"
              "  if (x==0 && x) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:12]: (warning) Logical conjunction always evaluates to false: x == 0 && x. [incorrectLogicOperator]\n", errout_str());

        check("void f(int x) {\n" // ast..
              "    if (y == 1 && x == 1 && x == 7) { }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:26]: (warning) Logical conjunction always evaluates to false: x == 1 && x == 7. [incorrectLogicOperator]\n", errout_str());

        check("void f(int x, int y) {\n"
              "    if (x != 1 || y != 1)\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int x, int y) {\n"
              "    if ((y == 1) && (x != 1) || (x != 3))\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int x, int y) {\n"
              "    if ((x != 1) || (x != 3) && (y == 1))\n"
              "        a++;\n"
              "}\n"
              );
        ASSERT_EQUALS("[test.cpp:2:12] -> [test.cpp:2:24]: (style) Condition 'x!=3' is always true [knownConditionTrueFalse]\n", errout_str());

        check("void f(int x) {\n"
              "    if ((x != 1) && (x != 3))\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int x) {\n"
              "    if ((x == 1) || (x == 3))\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int x, int y) {\n"
              "    if ((x != 1) || (y != 3))\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int x, int y) {\n"
              "    if ((x != hotdog) || (y != hotdog))\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int x, int y) {\n"
              "    if ((x != 5) || (y != 5))\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());


        check("void f(int x) {\n"
              "    if ((x != 5) || (x != 6))\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:18]: (warning) Logical disjunction always evaluates to true: x != 5 || x != 6. [incorrectLogicOperator]\n", errout_str());

        check("void f(unsigned int a, unsigned int b, unsigned int c) {\n"
              "    if((a != b) || (c != b) || (c != a))\n"
              "    {\n"
              "        return true;\n"
              "    }\n"
              "    return false;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:23] -> [test.cpp:2:35]: (style) Condition 'c!=a' is always false [knownConditionTrueFalse]\n", errout_str());
    }

    void incorrectLogicOperator2() {
        check("void f(float x) {\n"
              "    if ((x == 1) && (x == 1.0))\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int x) {\n"
              "    if ((x == 1) && (x == 0x00000001))\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:12] -> [test.cpp:2:24]: (style) Condition 'x==0x00000001' is always true [knownConditionTrueFalse]\n", errout_str());

        check("void f(int x) {\n"
              "    if (x == 1 && x == 3)\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:16]: (warning) Logical conjunction always evaluates to false: x == 1 && x == 3. [incorrectLogicOperator]\n", errout_str());

        check("void f(int x) {\n"
              "    if (x == 1.0 && x == 3.0)\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str()); // float comparisons with == and != are not checked right now - such comparison is a bad idea

        check("void f(float x) {\n"
              "    if (x == 1 && x == 1.0)\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void bar(float f) {\n" // #5246
              "    if ((f > 0) && (f < 1)) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int x) {\n"
              "    if (x < 1 && x > 1)\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:15]: (warning) Logical conjunction always evaluates to false: x < 1 && x > 1. [incorrectLogicOperator]\n", errout_str());

        check("void f(int x) {\n"
              "    if (x < 1.0 && x > 1.0)\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:17]: (warning) Logical conjunction always evaluates to false: x < 1.0 && x > 1.0. [incorrectLogicOperator]\n", errout_str());

        check("void f(int x) {\n"
              "    if (x < 1 && x > 1.0)\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:15]: (warning) Logical conjunction always evaluates to false: x < 1 && x > 1.0. [incorrectLogicOperator]\n", errout_str());

        check("void f(int x) {\n"
              "    if (x >= 1.0 && x <= 1.001)\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int x) {\n"
              "    if (x < 1 && x > 3)\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:15]: (warning) Logical conjunction always evaluates to false: x < 1 && x > 3. [incorrectLogicOperator]\n", errout_str());

        check("void f(float x) {\n"
              "    if (x < 1.0 && x > 3.0)\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:17]: (warning) Logical conjunction always evaluates to false: x < 1.0 && x > 3.0. [incorrectLogicOperator]\n", errout_str());

        check("void f(int x) {\n"
              "    if (1 > x && 3 < x)\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:15]: (warning) Logical conjunction always evaluates to false: x < 1 && x > 3. [incorrectLogicOperator]\n", errout_str());

        check("void f(int x) {\n"
              "    if (x < 3 && x > 1)\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int x) {\n"
              "    if (x > 3 || x < 10)\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:15]: (warning) Logical disjunction always evaluates to true: x > 3 || x < 10. [incorrectLogicOperator]\n", errout_str());

        check("void f(int x) {\n"
              "    if (x >= 3 || x <= 10)\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:16]: (warning) Logical disjunction always evaluates to true: x >= 3 || x <= 10. [incorrectLogicOperator]\n", errout_str());

        check("void f(int x) {\n"
              "    if (x >= 3 || x < 10)\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:16]: (warning) Logical disjunction always evaluates to true: x >= 3 || x < 10. [incorrectLogicOperator]\n", errout_str());

        check("void f(int x) {\n"
              "    if (x > 3 || x <= 10)\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:15]: (warning) Logical disjunction always evaluates to true: x > 3 || x <= 10. [incorrectLogicOperator]\n", errout_str());

        check("void f(int x) {\n"
              "    if (x > 3 || x < 3)\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int x) {\n"
              "    if (x >= 3 || x <= 3)\n"
              "        a++;\n"
              "}\n"
              );
        ASSERT_EQUALS("[test.cpp:2:16]: (warning) Logical disjunction always evaluates to true: x >= 3 || x <= 3. [incorrectLogicOperator]\n", errout_str());

        check("void f(int x) {\n"
              "    if (x >= 3 || x < 3)\n"
              "        a++;\n"
              "}\n"
              );
        ASSERT_EQUALS("[test.cpp:2:16]: (warning) Logical disjunction always evaluates to true: x >= 3 || x < 3. [incorrectLogicOperator]\n", errout_str());

        check("void f(int x) {\n"
              "    if (x > 3 || x <= 3)\n"
              "        a++;\n"
              "}\n"
              );
        ASSERT_EQUALS("[test.cpp:2:15]: (warning) Logical disjunction always evaluates to true: x > 3 || x <= 3. [incorrectLogicOperator]\n", errout_str());

        check("void f(int x) {\n"
              "   if((x==3) && (x!=4))\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:14]: (style) Redundant condition: The condition 'x != 4' is redundant since 'x == 3' is sufficient. [redundantCondition]\n", errout_str());

        check("void f(const std::string &s) {\n" // #8860
              "    const std::size_t p = s.find(\"42\");\n"
              "    const std::size_t * const ptr = &p;\n"
              "    if(p != std::string::npos && p == 0 && *ptr != 1){;}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:4:36] -> [test.cpp:4:49]: (style) Condition '*ptr!=1' is always true [knownConditionTrueFalse]\n", errout_str());

        check("void f(int x) {\n"
              "    if ((x!=4) && (x==3))\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:16]: (style) Redundant condition: The condition 'x != 4' is redundant since 'x == 3' is sufficient. [redundantCondition]\n", errout_str());

        check("void f(int x) {\n"
              "    if ((x==3) || (x!=4))\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:16]: (style) Redundant condition: The condition 'x == 3' is redundant since 'x != 4' is sufficient. [redundantCondition]\n", errout_str());

        check("void f(int x) {\n"
              "    if ((x!=4) || (x==3))\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:16]: (style) Redundant condition: The condition 'x == 3' is redundant since 'x != 4' is sufficient. [redundantCondition]\n", errout_str());

        check("void f(int x) {\n"
              "    if ((x==3) && (x!=3))\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:16]: (warning) Logical conjunction always evaluates to false: x == 3 && x != 3. [incorrectLogicOperator]\n", errout_str());

        check("void f(int x) {\n"
              "    if ((x==6) || (x!=6))\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:16]: (warning) Logical disjunction always evaluates to true: x == 6 || x != 6. [incorrectLogicOperator]\n", errout_str());

        check("void f(int x) {\n"
              "    if (x > 10 || x < 3)\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int x) {\n"
              "    if (x > 5 && x == 1)\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:15]: (warning) Logical conjunction always evaluates to false: x > 5 && x == 1. [incorrectLogicOperator]\n", errout_str());

        check("void f(int x) {\n"
              "    if (x > 5 && x == 6)\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:15]: (style) Redundant condition: The condition 'x > 5' is redundant since 'x == 6' is sufficient. [redundantCondition]\n", errout_str());

        // #3419
        check("void f() {\n"
              "    if ( &q != &a && &q != &b ) { }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #3676
        check("void f(int m_x2, int w, int x) {\n"
              "    if (x + w - 1 > m_x2 || m_x2 < 0 )\n"
              "        m_x2 = x + w - 1;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(float x) {\n" // x+1 => x
              "  if (x <= 1.0e20 && x >= -1.0e20) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(float x) {\n" // x+1 => x
              "  if (x >= 1.0e20 && x <= 1.0e21) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(float x) {\n" // x+1 => x
              "  if (x <= -1.0e20 && x >= -1.0e21) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
    }

    void incorrectLogicOperator3() {
        check("void f(int x, bool& b) {\n"
              "    b = x > 5 && x == 1;\n"
              "    c = x < 1 && x == 3;\n"
              "    d = x >= 5 && x == 1;\n"
              "    e = x <= 1 && x == 3;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:15]: (warning) Logical conjunction always evaluates to false: x > 5 && x == 1. [incorrectLogicOperator]\n"
                      "[test.cpp:3:15]: (warning) Logical conjunction always evaluates to false: x < 1 && x == 3. [incorrectLogicOperator]\n"
                      "[test.cpp:4:16]: (warning) Logical conjunction always evaluates to false: x >= 5 && x == 1. [incorrectLogicOperator]\n"
                      "[test.cpp:5:16]: (warning) Logical conjunction always evaluates to false: x <= 1 && x == 3. [incorrectLogicOperator]\n", errout_str());
    }

    void incorrectLogicOperator4() {
        check("#define ZERO 0\n"
              "void f(int x) {\n"
              "  if (x && x != ZERO) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int N) {\n" // #9789
              "    T a[20] = { 0 };\n"
              "    for (int i = 0; i < N; ++i) {\n"
              "        if (0 < a[i] && a[i] < 1) {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
    }

    void incorrectLogicOperator5() { // complex expressions
        check("void f(int x) {\n"
              "  if (x+3 > 2 || x+3 < 10) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:15]: (warning) Logical disjunction always evaluates to true: x+3 > 2 || x+3 < 10. [incorrectLogicOperator]\n", errout_str());
    }

    void incorrectLogicOperator6() { // char literals
        const Settings s = settingsBuilder(settings0).certainty(Certainty::inconclusive).build();
        check("void f(char x) {\n"
              "  if (x == '1' || x == '2') {}\n"
              "}\n", s);
        ASSERT_EQUALS("", errout_str());

        check("void f(char x) {\n"
              "  if (x == '1' && x == '2') {}\n"
              "}\n", s);
        ASSERT_EQUALS("[test.cpp:2:16]: (warning) Logical conjunction always evaluates to false: x == '1' && x == '2'. [incorrectLogicOperator]\n", errout_str());

        check("int f(char c) {\n"
              "  return (c >= 'a' && c <= 'z');\n"
              "}\n", s);
        ASSERT_EQUALS("", errout_str());

        check("int f(char c) {\n"
              "  return (c <= 'a' && c >= 'z');\n"
              "}\n", s);
        ASSERT_EQUALS("[test.cpp:2:20]: (warning, inconclusive) Logical conjunction always evaluates to false: c <= 'a' && c >= 'z'. [incorrectLogicOperator]\n", errout_str());

        check("int f(char c) {\n"
              "  return (c <= 'a' && c >= 'z');\n"
              "}\n"); // TODO: use s?
        ASSERT_EQUALS("[test.cpp:2:13] -> [test.cpp:2:25]: (style) Condition 'c>='z'' is always false [knownConditionTrueFalse]\n", errout_str());
    }

    void incorrectLogicOperator7() { // opposite expressions
        check("void f(int i) {\n"
              "  if (i || !i) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:9]: (warning) Logical disjunction always evaluates to true: i || !(i). [incorrectLogicOperator]\n", errout_str());

        check("void f(int a, int b) {\n"
              "  if (a>b || a<=b) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:11]: (warning) Logical disjunction always evaluates to true: a > b || a <= b. [incorrectLogicOperator]\n", errout_str());

        check("void f(int a, int b) {\n"
              "  if (a>b || a<b) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #6064 False positive incorrectLogicOperator - invalid assumption about template type?
        check("template<typename T> T icdf( const T uniform ) {\n"
              "   if ((0<uniform) && (uniform<1))\n"
              "     {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #6081 False positive: incorrectLogicOperator, with close negative comparisons
        check("double neg = -1.0 - 1.0e-13;\n"
              "void foo() {\n"
              "    if ((neg < -1.0) && (neg > -1.0 - 1.0e-12))\n"
              "        return;\n"
              "    else\n"
              "        return;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
    }

    void incorrectLogicOperator8() { // opposite expressions
        check("void f(int i) {\n"
              "  if (!(i!=10) && !(i!=20)) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:16]: (warning) Logical conjunction always evaluates to false: !(i != 10) && !(i != 20). [incorrectLogicOperator]\n", errout_str());
    }

    void incorrectLogicOperator9() { //  #6069 "False positive incorrectLogicOperator due to dynamic_cast"
        check("class MyType;\n"
              "class OtherType;\n"
              "void foo (OtherType* obj) {\n"
              "    assert((!obj) || dynamic_cast<MyType*>(obj));\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
    }

    void incorrectLogicOperator10() { //  #7794 - enum
        check("typedef enum { A, B } Type_t;\n"
              "void f(Type_t t) {\n"
              "    if ((t == A) && (t == B))\n"
              "    {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:18]: (warning) Logical conjunction always evaluates to false: t == 0 && t == 1. [incorrectLogicOperator]\n", errout_str());
    }

    void incorrectLogicOperator11() {
        check("void foo(int i, const int n) { if ( i < n && i == n ) {} }\n");
        ASSERT_EQUALS("[test.cpp:1:43]: (warning) Logical conjunction always evaluates to false: i < n && i == n. [incorrectLogicOperator]\n", errout_str());

        check("void foo(int i, const int n) { if ( i > n && i == n ) {} }\n");
        ASSERT_EQUALS("[test.cpp:1:43]: (warning) Logical conjunction always evaluates to false: i > n && i == n. [incorrectLogicOperator]\n", errout_str());

        check("void foo(int i, const int n) { if ( i == n && i > n ) {} }\n");
        ASSERT_EQUALS("[test.cpp:1:44]: (warning) Logical conjunction always evaluates to false: i == n && i > n. [incorrectLogicOperator]\n", errout_str());

        check("void foo(int i, const int n) { if ( i == n && i < n ) {} }\n");
        ASSERT_EQUALS("[test.cpp:1:44]: (warning) Logical conjunction always evaluates to false: i == n && i < n. [incorrectLogicOperator]\n", errout_str());
    }

    void incorrectLogicOperator12() { // #8696
        check("struct A {\n"
              "    void f() const;\n"
              "};\n"
              "void foo(A a, A b) {\n"
              "  A x = b;\n"
              "  A y = b;\n"
              "  y.f();\n"
              "  if (a > x && a < y)\n"
              "    return;\n"
              "}\n");
        ASSERT_EQUALS(
            "[test.cpp:5:9] -> [test.cpp:6:9] -> [test.cpp:8:13]: (warning) Logical conjunction always evaluates to false: a > x && a < y. [incorrectLogicOperator]\n",
            errout_str());

        check("struct A {\n"
              "    void f();\n"
              "};\n"
              "void foo(A a, A b) {\n"
              "  A x = b;\n"
              "  A y = b;\n"
              "  y.f();\n"
              "  if (a > x && a < y)\n"
              "    return;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void foo(A a, A b) {\n"
              "  A x = b;\n"
              "  A y = b;\n"
              "  y.f();\n"
              "  if (a > x && a < y)\n"
              "    return;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void foo(A a, A b) {\n"
              "  const A x = b;\n"
              "  const A y = b;\n"
              "  y.f();\n"
              "  if (a > x && a < y)\n"
              "    return;\n"
              "}\n");
        ASSERT_EQUALS(
            "[test.cpp:2:15] -> [test.cpp:3:15] -> [test.cpp:5:13]: (warning) Logical conjunction always evaluates to false: a > x && a < y. [incorrectLogicOperator]\n",
            errout_str());

        check("struct A {\n"
              "    void f() const;\n"
              "};\n"
              "void foo(A a) {\n"
              "  A x = a;\n"
              "  A y = a;\n"
              "  y.f();\n"
              "  if (a > x && a < y)\n"
              "    return;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:8:9]: (style) Condition 'a>x' is always false [knownConditionTrueFalse]\n"
                      "[test.cpp:8:18]: (style) Condition 'a<y' is always false [knownConditionTrueFalse]\n",
                      errout_str());

        check("struct A {\n"
              "    void f();\n"
              "};\n"
              "void foo(A a) {\n"
              "  A x = a;\n"
              "  A y = a;\n"
              "  y.f();\n"
              "  if (a > x && a < y)\n"
              "    return;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:8:9]: (style) Condition 'a>x' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void foo(A a) {\n"
              "  A x = a;\n"
              "  A y = a;\n"
              "  y.f();\n"
              "  if (a > x && a < y)\n"
              "    return;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:5:9]: (style) Condition 'a>x' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void foo(A a) {\n"
              "  const A x = a;\n"
              "  const A y = a;\n"
              "  y.f();\n"
              "  if (a > x && a < y)\n"
              "    return;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:5:9]: (style) Condition 'a>x' is always false [knownConditionTrueFalse]\n"
                      "[test.cpp:5:18]: (style) Condition 'a<y' is always false [knownConditionTrueFalse]\n",
                      errout_str());
    }

    void incorrectLogicOperator13() {
        // 8780
        check("void f(const int &v) {\n"
              "    const int x=v;\n"
              "    if ((v == 1) && (x == 2)) {;}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:17] -> [test.cpp:3:18]: (warning) Logical conjunction always evaluates to false: v == 1 && x == 2. [incorrectLogicOperator]\n", errout_str());

        check("void f2(const int *v) {\n"
              "    const int *x=v;\n"
              "    if ((*v == 1) && (*x == 2)) {;}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:18] -> [test.cpp:3:19]: (warning) Logical conjunction always evaluates to false: *(v) == 1 && *(x) == 2. [incorrectLogicOperator]\n", errout_str());
    }

    void incorrectLogicOperator14() {
        check("static const std ::string h;\n"
              "class i {\n"
              "public:\n"
              "  struct j {\n"
              "    std ::string k;\n"
              "    std ::string l;\n"
              "  };\n"
              "  struct a {\n"
              "    enum { m = 1 };\n"
              "  };\n"
              "} b;\n"
              "namespace n {\n"
              "class c;\n"
              "}\n"
              "struct o {\n"
              "  enum { p, d, q, r };\n"
              "  enum { e, f };\n"
              "\n"
              "public:\n"
              "  class j {\n"
              "  public:\n"
              "    class s {\n"
              "      std ::string a;\n"
              "    };\n"
              "  };\n"
              "};\n"
              "namespace n {\n"
              "class b;\n"
              "}\n"
              "namespace aa {\n"
              "class d {\n"
              "public:\n"
              "  char t;\n"
              "  enum {} u;\n"
              "};\n"
              "} // namespace aa\n"
              "namespace aa {\n"
              "struct e {};\n"
              "} // namespace aa\n"
              "class a;\n"
              "class w {\n"
              "public:\n"
              "  enum { x };\n"
              "  struct {\n"
              "  } y;\n"
              "  std ::string z;\n"
              "};\n"
              "class ab {\n"
              "  friend class c;\n"
              "\n"
              "public:\n"
              "  class ac {\n"
              "    void e(const ac &v) const;\n"
              "  };\n"
              "};\n"
              "class f;\n"
              "class ad {\n"
              "  friend class e;\n"
              "  enum { e, ae, ag, ah, ai, aj, ak, a, b };\n"
              "  class c {};\n"
              "  class d {\n"
              "    enum am { f, an, ao, ap, aq, ar, b, as, at, c, au };\n"
              "    enum av { aw, ax, ay, az, e, ba, bb, bc, bd, a };\n"
              "    struct b {\n"
              "      am action;\n"
              "      av c;\n"
              "    };\n"
              "  };\n"
              "  class e {\n"
              "  public:\n"
              "    std ::string e;\n"
              "    class f {\n"
              "    } f;\n"
              "    class be {\n"
              "    public:\n"
              "    };\n"
              "    std ::vector<be> bf;\n"
              "    enum { bg, b } c;\n"
              "  };\n"
              "  struct bh {\n"
              "    std ::map<int, d> b;\n"
              "  };\n"
              "  std ::map<std ::string, bh> bi;\n"
              "  struct {\n"
              "    int b;\n"
              "    char bj;\n"
              "  } bk;\n"
              "  class a {\n"
              "  public:\n"
              "    std ::set<std ::string> b;\n"
              "  };\n"
              "};\n"
              "class bl;\n"
              "class al;\n"
              "class bm;\n"
              "class f;\n"
              "class b;\n"
              "class bn;\n"
              "namespace bo {\n"
              "class bp {\n"
              "public:\n"
              "  typedef std ::pair<const f *, std ::string> bq;\n"
              "  typedef std ::list<bq> br;\n"
              "};\n"
              "const bo ::bp *dg(const f *a, const al *b);\n"
              "} // namespace bo\n"
              "const bn *dh(const f *d, bo ::bp ::br &bs);\n"
              "class f {\n"
              "public:\n"
              "  struct bt {};\n"
              "  std ::vector<a> f;\n"
              "};\n"
              "class bu;\n"
              "class a;\n"
              "class c;\n"
              "struct bv {};\n"
              "class af {\n"
              "private:\n"
              "public:\n"
              "  enum { b, d, e, f, c, bw };\n"
              "  void a(int c);\n"
              "  af *bx() const;\n"
              "};\n"
              "namespace by {\n"
              "class b;\n"
              "}\n"
              "class b {\n"
              "public:\n"
              "  bool d, c;\n"
              "};\n"
              "class bz;\n"
              "class f;\n"
              "class ca {\n"
              "  friend class b;\n"
              "\n"
              "public:\n"
              "  const bm *cb() const { return cc; }\n"
              "  f *d(f *e, bool f) const;\n"
              "  int e() { return ++cd; }\n"
              "  bl *const c;\n"
              "  bm *cc;\n"
              "  std ::map<std ::string, int> ce;\n"
              "  int cd;\n"
              "  bz *a;\n"
              "};\n"
              "namespace n {\n"
              "class c;\n"
              "class d;\n"
              "} // namespace n\n"
              "class cf {\n"
              "public:\n"
              "  explicit cf(const std ::string &aname);\n"
              "  cf(const std ::string &aname, const ca *cg, const al *ch, bl *ci)\n"
              "      : cj(cg), ck(ch), cl(ci), cn(aname) {}\n"
              "\n"
              "protected:\n"
              "  const ca *const cj;\n"
              "  const al *const ck;\n"
              "  bl *const cl;\n"
              "  const std ::string cn;\n"
              "};\n"
              "class cm : public cf {\n"
              "public:\n"
              "  void cp();\n"
              "  std ::string d() const;\n"
              "};\n"
              "struct co {\n"
              "  co();\n"
              "  const bu *a;\n"
              "  enum f {};\n"
              "  enum {\n"
              "    b = (1 << 0),\n"
              "    c = (1 << 1),\n"
              "  };\n"
              "  void d(bool e);\n"
              "};\n"
              "class bu {\n"
              "  friend class e;\n"
              "\n"
              "public:\n"
              "  struct f {};\n"
              "  enum { d, cr, cq, ct, cs, e, a, b, c, dd, cu, cv, cw, cx, cy, cz, da };\n"
              "  const f *db;\n"
              "  const af *dc;\n"
              "} f{};\n"
              "class bm {\n"
              "public:\n"
              "  std ::list<bu> df;\n"
              "  std ::vector<const bu *> de;\n"
              "  mutable std ::set<std ::string> f;\n"
              "};\n"
              "void cm ::cp() {\n"
              "  const bm *a = cj->cb();\n"
              "  for (const bu *b : a->de)\n"
              "    for (af *c = b->dc->bx();;) {\n"
              "      af *d = c;\n"
              "      af *e = c;\n"
              "      bool f(d);\n"
              "      bool g(e);\n"
              "      if (f && g)\n"
              "        ;\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:200:11] -> [test.cpp:200:16]: (style) Condition 'g' is always true [knownConditionTrueFalse]\n", errout_str());
    }

    void incorrectLogicOperator15() {
        // 10022
        check("struct PipeRoute {\n"
              "    std::deque<int> points;\n"
              "    std::deque<int> estimates;\n"
              "};\n"
              "void CleanPipeRoutes(std::map<int, PipeRoute*>& pipeRoutes) {\n"
              "    for (auto it = pipeRoutes.begin(); it != pipeRoutes.end(); ) {\n"
              "        PipeRoute* curRoute = it->second;\n"
              "        if (curRoute->points.empty() && curRoute->estimates.size() != 2)\n"
              "        {\n"
              "            delete curRoute;\n"
              "            it = pipeRoutes.erase(it);\n"
              "        }\n"
              "        else\n"
              "        {\n"
              "            ++it;\n"
              "        }\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
    }

    void incorrectLogicOperator16() { // #10070
        check("void foo(void* p) {\n"
              "    if (!p || p == -1) { }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
    }

    void incorrectLogicOperator18() { // #12282
        // long double literals out of the range of double are different values
        check("int f(long double x) {\n"
              "    return x > 1e400L && x < 1e500L;\n"
              "}\n"
              "int g() {\n"
              "    return 1e400L < 1e500L;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
    }

    void incorrectLogicOperatorBadCharLiteral() {
        check("void f(char c) {\n"
              "    if (c == '\\s' && c == '\\q') {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
    }

    void incorrectLogicOperator17() { // #12471
        check("struct R {\n"
              "    void set() { i = 1; }\n"
              "    int get() const { return i; }\n"
              "    int i;\n"
              "};\n"
              "struct P {\n"
              "    void f();\n"
              "    R* r;\n"
              "};\n"
              "void P::f() {\n"
              "    int a = r->get();\n"
              "    r->set();\n"
              "    if (a == 0 && r->get()) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
    }

    void secondAlwaysTrueFalseWhenFirstTrueError() {
        check("void f(void) {\n" // #8892
              "    const char c[1] = { \'x\' }; \n"
              "    if(c[0] == \'x\'){;}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:13]: (style) Condition 'c[0]=='x'' is always true [knownConditionTrueFalse]\n", errout_str());

        check("void f(int x) {\n"
              "    if (x > 5 && x != 1)\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:15]: (style) Redundant condition: The condition 'x != 1' is redundant since 'x > 5' is sufficient. [redundantCondition]\n", errout_str());

        check("void f(int x) {\n"
              "    if (x > 5 && x != 6)\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int x) {\n"
              "    if ((x > 5) && (x != 1))\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:17]: (style) Redundant condition: The condition 'x != 1' is redundant since 'x > 5' is sufficient. [redundantCondition]\n", errout_str());

        check("void f(int x) {\n"
              "    if ((x > 5) && (x != 6))\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int x, bool& b) {\n"
              "    b = x > 3 || x == 4;\n"
              "    c = x < 5 || x == 4;\n"
              "    d = x >= 3 || x == 4;\n"
              "    e = x <= 5 || x == 4;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:15]: (style) Redundant condition: The condition 'x == 4' is redundant since 'x > 3' is sufficient. [redundantCondition]\n"
                      "[test.cpp:3:15]: (style) Redundant condition: The condition 'x == 4' is redundant since 'x < 5' is sufficient. [redundantCondition]\n"
                      "[test.cpp:4:16]: (style) Redundant condition: The condition 'x == 4' is redundant since 'x >= 3' is sufficient. [redundantCondition]\n"
                      "[test.cpp:5:16]: (style) Redundant condition: The condition 'x == 4' is redundant since 'x <= 5' is sufficient. [redundantCondition]\n",
                      errout_str());

        check("void f(int x, bool& b) {\n"
              "    b = x > 5 || x != 1;\n"
              "    c = x < 1 || x != 3;\n"
              "    d = x >= 5 || x != 1;\n"
              "    e = x <= 1 || x != 3;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:15]: (style) Redundant condition: The condition 'x > 5' is redundant since 'x != 1' is sufficient. [redundantCondition]\n"
                      "[test.cpp:3:15]: (style) Redundant condition: The condition 'x < 1' is redundant since 'x != 3' is sufficient. [redundantCondition]\n"
                      "[test.cpp:4:16]: (style) Redundant condition: The condition 'x >= 5' is redundant since 'x != 1' is sufficient. [redundantCondition]\n"
                      "[test.cpp:5:16]: (style) Redundant condition: The condition 'x <= 1' is redundant since 'x != 3' is sufficient. [redundantCondition]\n",
                      errout_str());

        check("void f(int x, bool& b) {\n"
              "    b = x > 6 && x > 5;\n"
              "    c = x > 5 || x > 6;\n"
              "    d = x < 6 && x < 5;\n"
              "    e = x < 5 || x < 6;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:15]: (style) Redundant condition: The condition 'x > 5' is redundant since 'x > 6' is sufficient. [redundantCondition]\n"
                      "[test.cpp:3:15]: (style) Redundant condition: The condition 'x > 6' is redundant since 'x > 5' is sufficient. [redundantCondition]\n"
                      "[test.cpp:4:15]: (style) Redundant condition: The condition 'x < 6' is redundant since 'x < 5' is sufficient. [redundantCondition]\n"
                      "[test.cpp:5:15]: (style) Redundant condition: The condition 'x < 5' is redundant since 'x < 6' is sufficient. [redundantCondition]\n",
                      errout_str());

        check("void f(double x, bool& b) {\n"
              "    b = x > 6.5 && x > 5.5;\n"
              "    c = x > 5.5 || x > 6.5;\n"
              "    d = x < 6.5 && x < 5.5;\n"
              "    e = x < 5.5 || x < 6.5;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:17]: (style) Redundant condition: The condition 'x > 5.5' is redundant since 'x > 6.5' is sufficient. [redundantCondition]\n"
                      "[test.cpp:3:17]: (style) Redundant condition: The condition 'x > 6.5' is redundant since 'x > 5.5' is sufficient. [redundantCondition]\n"
                      "[test.cpp:4:17]: (style) Redundant condition: The condition 'x < 6.5' is redundant since 'x < 5.5' is sufficient. [redundantCondition]\n"
                      "[test.cpp:5:17]: (style) Redundant condition: The condition 'x < 5.5' is redundant since 'x < 6.5' is sufficient. [redundantCondition]\n",
                      errout_str());

        check("void f(const char *p) {\n" // #10320
              "    if (!p || !*p || *p != 'x') {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:19]: (style) Redundant condition: The condition '!*p' is redundant since '*p != 'x'' is sufficient. [redundantCondition]\n",
                      errout_str());
    }

    void incorrectLogicOp_condSwapping() {
        check("void f(int x) {\n"
              "    if (x < 1 && x > 3)\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:15]: (warning) Logical conjunction always evaluates to false: x < 1 && x > 3. [incorrectLogicOperator]\n", errout_str());

        check("void f(int x) {\n"
              "    if (1 > x && x > 3)\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:15]: (warning) Logical conjunction always evaluates to false: x < 1 && x > 3. [incorrectLogicOperator]\n", errout_str());

        check("void f(int x) {\n"
              "    if (x < 1 && 3 < x)\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:15]: (warning) Logical conjunction always evaluates to false: x < 1 && x > 3. [incorrectLogicOperator]\n", errout_str());

        check("void f(int x) {\n"
              "    if (1 > x && 3 < x)\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:15]: (warning) Logical conjunction always evaluates to false: x < 1 && x > 3. [incorrectLogicOperator]\n", errout_str());

        check("void f(int x) {\n"
              "    if (x > 3 && x < 1)\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:15]: (warning) Logical conjunction always evaluates to false: x > 3 && x < 1. [incorrectLogicOperator]\n", errout_str());

        check("void f(int x) {\n"
              "    if (3 < x && x < 1)\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:15]: (warning) Logical conjunction always evaluates to false: x > 3 && x < 1. [incorrectLogicOperator]\n", errout_str());

        check("void f(int x) {\n"
              "    if (x > 3 && 1 > x)\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:15]: (warning) Logical conjunction always evaluates to false: x > 3 && x < 1. [incorrectLogicOperator]\n", errout_str());

        check("void f(int x) {\n"
              "    if (3 < x && 1 > x)\n"
              "        a++;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:15]: (warning) Logical conjunction always evaluates to false: x > 3 && x < 1. [incorrectLogicOperator]\n", errout_str());
    }

    void modulo() {
        check("bool f(bool& b1, bool& b2, bool& b3) {\n"
              "    b1 = a % 5 == 4;\n"
              "    b2 = a % c == 100000;\n"
              "    b3 = a % 5 == c;\n"
              "    return a % 5 == 5-p;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("bool f(bool& b1, bool& b2, bool& b3, bool& b4, bool& b5) {\n"
              "    b1 = a % 5 < 5;\n"
              "    b2 = a % 5 <= 5;\n"
              "    b3 = a % 5 == 5;\n"
              "    b4 = a % 5 != 5;\n"
              "    b5 = a % 5 >= 5;\n"
              "    return a % 5 > 5;\n"
              "}\n");
        ASSERT_EQUALS(
            "[test.cpp:2:16]: (warning) Comparison of modulo result is predetermined, because it is always less than 5. [moduloAlwaysTrueFalse]\n"
            "[test.cpp:3:16]: (warning) Comparison of modulo result is predetermined, because it is always less than 5. [moduloAlwaysTrueFalse]\n"
            "[test.cpp:4:16]: (warning) Comparison of modulo result is predetermined, because it is always less than 5. [moduloAlwaysTrueFalse]\n"
            "[test.cpp:5:16]: (warning) Comparison of modulo result is predetermined, because it is always less than 5. [moduloAlwaysTrueFalse]\n"
            "[test.cpp:6:16]: (warning) Comparison of modulo result is predetermined, because it is always less than 5. [moduloAlwaysTrueFalse]\n"
            "[test.cpp:7:18]: (warning) Comparison of modulo result is predetermined, because it is always less than 5. [moduloAlwaysTrueFalse]\n",
            errout_str());

        check("void f(bool& b1, bool& b2) {\n"
              "    b1 = bar() % 5 < 889;\n"
              "    if(x[593] % 5 <= 5)\n"
              "        b2 = x.a % 5 == 5;\n"
              "}\n");
        ASSERT_EQUALS(
            "[test.cpp:2:20]: (warning) Comparison of modulo result is predetermined, because it is always less than 5. [moduloAlwaysTrueFalse]\n"
            "[test.cpp:3:19]: (warning) Comparison of modulo result is predetermined, because it is always less than 5. [moduloAlwaysTrueFalse]\n"
            "[test.cpp:4:22]: (warning) Comparison of modulo result is predetermined, because it is always less than 5. [moduloAlwaysTrueFalse]\n",
            errout_str());

        check("void f() {\n"
              "    if (a % 2 + b % 2 == 2)\n"
              "        foo();\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
    }

    void oppositeInnerCondition() {
        check("void foo(int a, int b) {\n"
              "    if(a==b)\n"
              "        if(a!=b)\n"
              "            cout << a;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:9] -> [test.cpp:3:13]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n", errout_str());

        check("bool foo(int a, int b) {\n"
              "    if(a==b)\n"
              "        return a!=b;\n"
              "    return false;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:9] -> [test.cpp:3:17]: (warning) Opposite inner 'return' condition leads to a dead code block. [oppositeInnerCondition]\n", errout_str());

        check("void foo(int a, int b) {\n"
              "    if(a==b)\n"
              "        if(b!=a)\n"
              "            cout << a;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:9] -> [test.cpp:3:13]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n", errout_str());

        check("void foo(int a) {\n"
              "    if(a >= 50) {\n"
              "        if(a < 50)\n"
              "            cout << a;\n"
              "        else\n"
              "            cout << 100;\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:10] -> [test.cpp:3:14]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n", errout_str());

        // #4186
        check("void foo(int a) {\n"
              "    if(a >= 50) {\n"
              "        if(a > 50)\n"
              "            cout << a;\n"
              "        else\n"
              "            cout << 100;\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // 4170
        check("class foo {\n"
              "    void bar() {\n"
              "        if (tok == '(') {\n"
              "            next();\n"
              "            if (tok == ',') {\n"
              "                next();\n"
              "                if (tok != ',') {\n"
              "                    op->reg2 = asm_parse_reg();\n"
              "                }\n"
              "                skip(',');\n"
              "            }\n"
              "        }\n"
              "    }\n"
              "    void next();\n"
              "    const char *tok;\n"
              "};\n");
        ASSERT_EQUALS("", errout_str());

        check("void foo(int i)\n"
              "{\n"
              "   if(i > 5) {\n"
              "       i = bar();\n"
              "       if(i < 5) {\n"
              "           cout << a;\n"
              "       }\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void foo(int& i) {\n"
              "    i=6;\n"
              "}\n"
              "void bar(int i) {\n"
              "    if(i>5) {\n"
              "        foo(i);\n"
              "        if(i<5) {\n"
              "        }\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void foo(int& i);\n"
              "void bar() {\n"
              "    int i; i = func();\n"
              "    if(i>5) {\n"
              "        foo(i);\n"
              "        if(i<5) {\n"
              "        }\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void foo(int i);\n"
              "void bar(int i) {\n"
              "    if(i>5) {\n"
              "        foo(i);\n"
              "        if(i<5) {\n"
              "        }\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:9] -> [test.cpp:5:13]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n", errout_str());

        check("void foo(const int &i);\n"
              "void bar(int i) {\n"
              "    if(i>5) {\n"
              "        foo(i);\n"
              "        if(i<5) {\n"
              "        }\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:9] -> [test.cpp:5:13]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n", errout_str());

        check("void foo(int i);\n"
              "void bar() {\n"
              "    int i; i = func();\n"
              "    if(i>5) {\n"
              "        foo(i);\n"
              "        if(i<5) {\n"
              "        }\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:4:9] -> [test.cpp:6:13]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n", errout_str());

        check("class C { void f(int &i) const; };\n" // #7028 - variable is changed by const method
              "void foo(C c, int i) {\n"
              "  if (i==5) {\n"
              "    c.f(i);\n"
              "    if (i != 5) {}\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // see linux revision 1f80c0cc
        check("int generic_write_sync(int,int,int);\n"
              "\n"
              "void cifs_writev(int i) {\n"
              "   int rc = __generic_file_aio_write();\n"
              "   if (rc > 0){\n"
              "       err = generic_write_sync(file, iocb->ki_pos - rc, rc);\n"
              "       if(rc < 0) {\n"  // <- condition is always false
              "           err = rc;\n"
              "       }\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:5:11] -> [test.cpp:7:14]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n", errout_str());


        // #5874 - array
        check("void testOppositeConditions2() {\n"
              "  int array[2] = { 0, 0 };\n"
              "  if (array[0] < 2) {\n"
              "    array[0] += 5;\n"
              "    if (array[0] > 2) {}\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #6227 - FP caused by simplifications of casts and known variables
        check("void foo(A *a) {\n"
              "   if(a) {\n"
              "       B *b = dynamic_cast<B*>(a);\n"
              "       if(!b) {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void foo(int a) {\n"
              "   if(a) {\n"
              "       int b = a;\n"
              "       if(!b) {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:16] -> [test.cpp:2:7] -> [test.cpp:4:11]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n", errout_str());

        check("void foo(unsigned u) {\n"
              "  if (u != 0) {\n"
              "    for (int i=0; i<32; i++) {\n"
              "      if (u == 0) {}\n"  // <- don't warn
              "      u = x;\n"
              "    }\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #8186
        check("void f() {\n"
              "  for (int i=0;i<4;i++) {\n"
              "    if (i==5) {}\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:17] -> [test.cpp:3:10]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n", errout_str());

        // #8938
        check("void Delete(SS_CELLCOORD upperleft) {\n"
              "    if ((upperleft.Col == -1) && (upperleft.Row == -1)) {\n"
              "        GetActiveCell(&(upperleft.Col), &(upperleft.Row));\n"
              "        if (upperleft.Row == -1) {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #9702
        check("struct A {\n"
              "    void DoTest() {\n"
              "        if (!IsSet()) {\n"
              "            m_value = true;\n"
              "            if (IsSet());\n"
              "        }\n"
              "    }\n"
              "    bool IsSet() const { return m_value; }\n"
              "    bool m_value = false;\n"
              "};\n");
        ASSERT_EQUALS("", errout_str());

        // #12725
        check("bool f(bool b) {\n"
              "    if (b)\n"
              "        return !b;\n"
              "    b = g();\n"
              "    return b;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
    }

    void oppositeInnerConditionPointers() {
        check("void f(struct ABC *abc) {\n"
              "   struct AB *ab = abc->ab;\n"
              "   if (ab->a == 123){\n"
              "       do_something(abc);\n" // might change ab->a
              "       if (ab->a != 123) {\n"
              "           err = rc;\n"
              "       }\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void Fred::f() {\n" // daca: ace
              "  if (this->next_ == map_man_->table_) {\n"
              "    this->next_ = n;\n"
              "    if (this->next_ != map_man_->table_) {}\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void test(float *f) {\n" // #7405
              "  if(*f>10) {\n"
              "    (*f) += 0.1f;\n"
              "    if(*f<10) {}\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("int * f(int * x, int * y) {\n"
              "    if(!x) return x;\n"
              "    return y;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
    }

    void oppositeInnerConditionClass() {
        // #6095 - calling member function that might change the state
        check("void f() {\n"
              "  const Fred fred;\n" // <- fred is const, warn
              "  if (fred.isValid()) {\n"
              "    fred.dostuff();\n"
              "    if (!fred.isValid()) {}\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:19] -> [test.cpp:5:9]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n", errout_str());

        check("class Fred { public: bool isValid() const; void dostuff() const; };\n"
              "void f() {\n"
              "  Fred fred;\n"
              "  if (fred.isValid()) {\n"
              "    fred.dostuff();\n" // <- dostuff() is const, warn
              "    if (!fred.isValid()) {}\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:4:19] -> [test.cpp:6:9]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n", errout_str());

        check("void f() {\n"
              "  Fred fred;\n"
              "  if (fred.isValid()) {\n"
              "    fred.dostuff();\n"
              "    if (!fred.isValid()) {}\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #6385 "crash in Variable::getFlag()"
        check("class TranslationHandler {\n"
              "QTranslator *mTranslator;\n"
              "void SetLanguage() {\n"
              "   if (mTranslator) {\n"
              "             qApp->removeTranslator(mTranslator);\n"
              "        }\n"
              "   }\n"
              "};\n");
        ASSERT_EQUALS("", errout_str()); // just don't crash...

        check("bool f(std::ofstream &CFileStream) {\n" // #8198
              "  if(!CFileStream.good()) { return; }\n"
              "  CFileStream << \"abc\";\n"
              "  if (!CFileStream.good()) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
    }

    void oppositeInnerConditionUndeclaredVariable() {
        // #5731 - fp when undeclared variable is used
        check("void f() {\n"
              "   if (x == -1){\n"
              "       x = do_something();\n"
              "       if (x != -1) {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #5750 - another fp when undeclared variable is used
        check("void f() {\n"
              "   if (r < w){\n"
              "       r += 3;\n"
              "       if (r > w) {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #6574 - another fp when undeclared variable is used
        check("void foo() {\n"
              "   if(i) {\n"
              "       i++;\n"
              "       if(!i) {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // undeclared array
        check("void f(int x) {\n"
              "  if (a[x] > 0) {\n"
              "    a[x] -= dt;\n"
              "    if (a[x] < 0) {}\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #6313 - false positive: opposite conditions in nested if blocks when condition changed
        check("void Foo::Bar() {\n"
              "   if(var){\n"
              "      --var;\n"
              "      if(!var){}\n"
              "      else {}\n"
              "   }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // daca hyphy
        check("bool f() {\n"
              "  if (rec.lLength==0) {\n"
              "    rec.Delete(i);\n"
              "    if (rec.lLength!=0) {}\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
    }

    void oppositeInnerConditionAlias() {
        check("void f() {\n"
              "  struct S s;\n"
              "  bool hasFailed = false;\n"
              "  s.status = &hasFailed;\n"
              "\n"
              "  if (! hasFailed) {\n"
              "    doStuff(&s);\n"
              "    if (hasFailed) {}\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:6:7]: (style) Condition '!hasFailed' is always true [knownConditionTrueFalse]\n", errout_str());
    }

    void oppositeInnerCondition2() {
        // first comparison: <
        check("void f(int x) {\n"
              "\n"
              "  if (x<4) {\n"
              "    if (x==5) {}\n" // <- Warning
              "  }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:8] -> [test.cpp:4:10]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n",
                      errout_str());
        check("void f(int x) {\n"
              "\n"
              "  if (x<4) {\n"
              "    if (x!=5) {}\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:8] -> [test.cpp:4:10]: (style) Condition 'x!=5' is always true [knownConditionTrueFalse]\n", errout_str());
        check("void f(int x) {\n"
              "\n"
              "  if (x<4) {\n"
              "    if (x>5) {}\n" // <- Warning
              "  }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:8] -> [test.cpp:4:10]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n",
                      errout_str());
        check("void f(int x) {\n"
              "\n"
              "  if (x<4) {\n"
              "    if (x>=5) {}\n" // <- Warning
              "  }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:8] -> [test.cpp:4:10]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n",
                      errout_str());
        check("void f(int x) {\n"
              "\n"
              "  if (x<4) {\n"
              "    if (x<5) {}\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:8] -> [test.cpp:4:10]: (style) Condition 'x<5' is always true [knownConditionTrueFalse]\n", errout_str());
        check("void f(int x) {\n"
              "\n"
              "  if (x<4) {\n"
              "    if (x<=5) {}\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:8] -> [test.cpp:4:10]: (style) Condition 'x<=5' is always true [knownConditionTrueFalse]\n", errout_str());

        check("void f(int x) {\n"
              "\n"
              "  if (x<5) {\n"
              "    if (x==4) {}\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
        check("void f(int x) {\n"
              "\n"
              "  if (x<5) {\n"
              "    if (x!=4) {}\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
        check("void f(int x) {\n"
              "\n"
              "  if (x<5) {\n"
              "    if (x!=6) {}\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:8] -> [test.cpp:4:10]: (style) Condition 'x!=6' is always true [knownConditionTrueFalse]\n", errout_str());
        check("void f(int x) {\n"
              "\n"
              "  if (x<5) {\n"
              "    if (x>4) {}\n" // <- Warning
              "  }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:8] -> [test.cpp:4:10]: (style) Condition 'x>4' is always false [knownConditionTrueFalse]\n", errout_str());
        check("void f(int x) {\n"
              "\n"
              "  if (x<5) {\n"
              "    if (x>=4) {}\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
        check("void f(int x) {\n"
              "\n"
              "  if (x<5) {\n"
              "    if (x<4) {}\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
        check("void f(int x) {\n"
              "\n"
              "  if (x<5) {\n"
              "    if (x<=4) {}\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:8] -> [test.cpp:4:10]: (style) Condition 'x<=4' is always true [knownConditionTrueFalse]\n", errout_str());

        // first comparison: >
        check("void f(int x) {\n"
              "\n"
              "  if (x>4) {\n"
              "    if (x==5) {}\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
        check("void f(int x) {\n"
              "\n"
              "  if (x>4) {\n"
              "    if (x>5) {}\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
        check("void f(int x) {\n"
              "\n"
              "  if (x>4) {\n"
              "    if (x>=5) {}\n" // <- Warning
              "  }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:8] -> [test.cpp:4:10]: (style) Condition 'x>=5' is always true [knownConditionTrueFalse]\n", errout_str());
        check("void f(int x) {\n"
              "\n"
              "  if (x>4) {\n"
              "    if (x<5) {}\n" // <- Warning
              "  }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:8] -> [test.cpp:4:10]: (style) Condition 'x<5' is always false [knownConditionTrueFalse]\n", errout_str());
        check("void f(int x) {\n"
              "\n"
              "  if (x>4) {\n"
              "    if (x<=5) {}\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int x) {\n"
              "\n"
              "  if (x>5) {\n"
              "    if (x==4) {}\n" // <- Warning
              "  }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:8] -> [test.cpp:4:10]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n",
                      errout_str());
        check("void f(int x) {\n"
              "\n"
              "  if (x>5) {\n"
              "    if (x>4) {}\n" // <- Warning
              "  }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:8] -> [test.cpp:4:10]: (style) Condition 'x>4' is always true [knownConditionTrueFalse]\n", errout_str());
        check("void f(int x) {\n"
              "\n"
              "  if (x>5) {\n"
              "    if (x>=4) {}\n" // <- Warning
              "  }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:8] -> [test.cpp:4:10]: (style) Condition 'x>=4' is always true [knownConditionTrueFalse]\n", errout_str());
        check("void f(int x) {\n"
              "\n"
              "  if (x>5) {\n"
              "    if (x<4) {}\n" // <- Warning
              "  }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:8] -> [test.cpp:4:10]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n",
                      errout_str());
        check("void f(int x) {\n"
              "\n"
              "  if (x>5) {\n"
              "    if (x<=4) {}\n" // <- Warning
              "  }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:8] -> [test.cpp:4:10]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n",
                      errout_str());

        check("void f(int x) {\n"
              "  if (x < 4) {\n"
              "    if (10 < x) {}\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:9] -> [test.cpp:3:12]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n", errout_str());
    }

    void oppositeInnerCondition3() {
        check("void f3(char c) { if(c=='x') if(c=='y') {}}\n");
        ASSERT_EQUALS("[test.cpp:1:23] -> [test.cpp:1:34]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n", errout_str());

        check("void f4(char *p) { if(*p=='x') if(*p=='y') {}}\n");
        ASSERT_EQUALS("[test.cpp:1:25] -> [test.cpp:1:37]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n", errout_str());

        check("void f5(const char * const p) { if(*p=='x') if(*p=='y') {}}\n");
        ASSERT_EQUALS("[test.cpp:1:38] -> [test.cpp:1:50]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n", errout_str());

        check("void f5(const char * const p) { if('x'==*p) if('y'==*p) {}}\n");
        ASSERT_EQUALS("[test.cpp:1:39] -> [test.cpp:1:51]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n", errout_str());

        check("void f6(char * const p) { if(*p=='x') if(*p=='y') {}}\n");
        ASSERT_EQUALS("[test.cpp:1:32] -> [test.cpp:1:44]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n", errout_str());

        check("void f7(const char * p) { if(*p=='x') if(*p=='y') {}}\n");
        ASSERT_EQUALS("[test.cpp:1:32] -> [test.cpp:1:44]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n", errout_str());

        check("void f8(int i) { if(i==4) if(i==2) {}}\n");
        ASSERT_EQUALS("[test.cpp:1:22] -> [test.cpp:1:31]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n", errout_str());

        check("void f9(int *p) { if (*p==4) if(*p==2) {}}\n");
        ASSERT_EQUALS("[test.cpp:1:25] -> [test.cpp:1:35]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n", errout_str());

        check("void f10(int * const p) { if (*p==4) if(*p==2) {}}\n");
        ASSERT_EQUALS("[test.cpp:1:33] -> [test.cpp:1:43]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n", errout_str());

        check("void f11(const int *p) { if (*p==4) if(*p==2) {}}\n");
        ASSERT_EQUALS("[test.cpp:1:32] -> [test.cpp:1:42]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n", errout_str());

        check("void f12(const int * const p) { if (*p==4) if(*p==2) {}}\n");
        ASSERT_EQUALS("[test.cpp:1:39] -> [test.cpp:1:49]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n", errout_str());

        check("struct foo {\n"
              "    int a;\n"
              "    int b;\n"
              "};\n"
              "void f(foo x) { if(x.a==4) if(x.b==2) {}}\n");
        ASSERT_EQUALS("", errout_str());

        check("struct foo {\n"
              "    int a;\n"
              "    int b;\n"
              "};\n"
              "void f(foo x) { if(x.a==4) if(x.b==4) {}}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f3(char a, char b) { if(a==b) if(a==0) {}}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int x) { if (x == 1) if (x != 1) {} }\n");
        ASSERT_EQUALS("[test.cpp:1:23] -> [test.cpp:1:35]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n", errout_str());
    }

    void oppositeInnerConditionAnd() {
        check("void f(int x) {\n"
              "  if (a>3 && x > 100) {\n"
              "    if (x < 10) {}\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:16] -> [test.cpp:3:11]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n", errout_str());

        check("void f(bool x, const int a, const int b) {\n"
              "        if(x && a < b)\n"
              "            if( x && a > b){}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:14] -> [test.cpp:3:19]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n", errout_str());
    }

    void oppositeInnerConditionOr()
    {
        check("void f(int x) {\n"
              "    if (x == 1 || x == 2) {\n"
              "        if (x == 3) {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:16] -> [test.cpp:3:15]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n",
                      errout_str());

        check("void f(int x) {\n"
              "    if (x == 1 || x == 2) {\n"
              "        if (x == 1) {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int x) {\n"
              "    if (x == 1 || x == 2) {\n"
              "        if (x == 2) {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(std::string x) {\n"
              "    if (x == \"1\" || x == \"2\") {\n"
              "        if (x == \"1\") {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int x) {\n"
              "    if (x < 1 || x > 3) {\n"
              "        if (x == 3) {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:15] -> [test.cpp:3:15]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n",
                      errout_str());
    }

    void oppositeInnerConditionEmpty() {
        check("void f1(const std::string &s) { if(s.size() > 42) if(s.empty()) {}}\n");
        ASSERT_EQUALS("[test.cpp:1:45] -> [test.cpp:1:61]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n", errout_str());

        check("void f1(const std::string &s) { if(s.size() > 0) if(s.empty()) {}}\n");
        ASSERT_EQUALS("[test.cpp:1:45] -> [test.cpp:1:60]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n", errout_str());

        check("void f1(const std::string &s) { if(s.size() < 0) if(s.empty()) {}} \n"); // <- CheckOther reports: checking if unsigned expression is less than zero
        ASSERT_EQUALS("[test.cpp:1:45] -> [test.cpp:1:60]: (style) Condition 's.empty()' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void f1(const std::string &s) { if(s.empty()) if(s.size() > 42) {}}\n");
        ASSERT_EQUALS("[test.cpp:1:43] -> [test.cpp:1:59]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n", errout_str());

        check("template<class T> void f1(const T &s) { if(s.size() > 42) if(s.empty()) {}}\n");
        ASSERT_EQUALS("", errout_str()); //We don't know the type of T so we don't know the relationship between size() and empty(). e.g. s might be a 50 tonne truck with nothing in it.

        check("void f2(const std::wstring &s) { if(s.empty()) if(s.size() > 42) {}}\n");
        ASSERT_EQUALS("[test.cpp:1:44] -> [test.cpp:1:60]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n", errout_str());

        check("void f1(QString s) { if(s.isEmpty()) if(s.length() > 42) {}}\n");
        ASSERT_EQUALS("[test.cpp:1:34] -> [test.cpp:1:52]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n", errout_str());

        check("void f1(const std::string &s, bool b) { if(s.empty() || ((s.size() == 1) && b)) {}}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f1(const std::string &x, const std::string &y) { if(x.size() > 42) if(y.empty()) {}}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f1(const std::string &x, const std::string &y) { if(y.empty()) if(x.size() > 42) {}}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f1(const std::string v[10]) { if(v[0].size() > 42) if(v[1].empty()) {}}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f1(const std::string &s) { if(s.size() <= 1) if(s.empty()) {}}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f1(const std::string &s) { if(s.size() <= 2) if(s.empty()) {}}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f1(const std::string &s) { if(s.size() < 2) if(s.empty()) {}}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f1(const std::string &s) { if(s.size() >= 0) if(s.empty()) {}} \n"); // CheckOther says: Unsigned expression 's.size()' can't be negative so it is unnecessary to test it. [unsignedPositive]
        ASSERT_EQUALS("", errout_str());

        check("void f1(const std::string &s) { if(42 < s.size()) if(s.empty()) {}}\n");
        ASSERT_EQUALS("[test.cpp:1:39] -> [test.cpp:1:61]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n", errout_str());

        check("void f1(const std::string &s) { if(s.empty()) if(42 < s.size()) {}}\n");
        ASSERT_EQUALS("[test.cpp:1:43] -> [test.cpp:1:53]: (warning) Opposite inner 'if' condition leads to a dead code block. [oppositeInnerCondition]\n", errout_str());

        check("void f(const std::string& s, int n) {\n" // #14716
              "    if (s.size() < n)\n"
              "        if (s.empty()) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // TODO: These are identical condition since size cannot be negative
        check("void f1(const std::string &s) { if(s.size() <= 0) if(s.empty()) {}}\n");
        ASSERT_EQUALS("", errout_str());

        // TODO: These are identical condition since size cannot be negative
        check("void f1(const std::string &s) { if(s.size() < 1) if(s.empty()) {}}\n");
        ASSERT_EQUALS("", errout_str());
    }

    void oppositeInnerConditionFollowVar() {
        check("struct X {\n"
              "    void f() {\n"
              "        const int flag = get();\n"
              "        if (flag) {\n"
              "            bar();\n"
              "            if (!get()) {}\n"
              "        }\n"
              "    }\n"
              "    void bar();\n"
              "    int get() const;\n"
              "};\n");
        ASSERT_EQUALS("", errout_str());

        check("struct CD {\n"
              "    bool state;\n"
              "    void foo()  {\n"
              "        const bool flag = this->get();\n"
              "        if (flag) {\n"
              "            this->bar();\n"
              "            if (!this->get()) return;\n"
              "        }\n"
              "    }\n"
              "    bool get() const;\n"
              "    void bar();\n"
              "};\n");
        ASSERT_EQUALS("", errout_str());

        check("class C {\n"
              "public:\n"
              "  bool f() const { return x > 0; }\n"
              "  void g();\n"
              "  int x = 0;\n"
              "};\n"
              "\n"
              "void C::g() {\n"
              "  bool b = f();\n"
              "  x += 1;\n"
              "  if (!b && f()) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(double d) {\n"
              "    if (d != 0) {\n"
              "        int i = d;\n"
              "        if (i == 0) {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
    }

    void oppositeInnerConditionLambda() {
        check("void f() {\n" // #13728
              "    for (int i = 0; i < 2;) {\n"
              "        auto inc = [&]() {\n"
              "            if (i >= 2)\n"
              "                throw 0;\n"
              "            return i++;\n"
              "        };\n"
              "        inc();\n"
              "        inc();\n"
              "        inc();\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
    }

    void identicalInnerCondition() {
        check("void f1(int a, int b) { if(a==b) if(a==b) {}}\n");
        ASSERT_EQUALS("[test.cpp:1:29] -> [test.cpp:1:38]: (warning) Identical inner 'if' condition is always true. [identicalInnerCondition]\n", errout_str());

        check("void f2(int a, int b) { if(a!=b) if(a!=b) {}}\n");
        ASSERT_EQUALS("[test.cpp:1:29] -> [test.cpp:1:38]: (warning) Identical inner 'if' condition is always true. [identicalInnerCondition]\n", errout_str());

        // #6645 false negative: condition is always false
        check("void f(bool a, bool b) {\n"
              "  if(a && b) {\n"
              "     if(a) {}\n"
              "     else  {}\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:6] -> [test.cpp:3:9]: (warning) Identical inner 'if' condition is always true. [identicalInnerCondition]\n", errout_str());

        check("bool f(int a, int b) {\n"
              "    if(a == b) { return a == b; }\n"
              "    return false;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:10] -> [test.cpp:2:27]: (warning) Identical inner 'return' condition is always true. [identicalInnerCondition]\n", errout_str());

        check("bool f(bool a) {\n"
              "    if(a) { return a; }\n"
              "    return false;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("int* f(int* a, int * b) {\n"
              "    if(a) { return a; }\n"
              "    return b;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("int* f(std::shared_ptr<int> a, std::shared_ptr<int> b) {\n"
              "    if(a.get()) { return a.get(); }\n"
              "    return b.get();\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("struct A { int * x; };\n"
              "int* f(A a, int * b) {\n"
              "    if(a.x) { return a.x; }\n"
              "    return b;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f() {\n"
              "    uint32_t value;\n"
              "    get_value(&value);\n"
              "    int opt_function_capable = (value >> 28) & 1;\n"
              "    if (opt_function_capable) {\n"
              "        value = 0;\n"
              "        get_value (&value);\n"
              "        if ((value >> 28) & 1) {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        checkP("#define TYPE_1 \"a\"\n" // #13202
               "#define TYPE_2 \"b\"\n"
               "#define TYPE_3 \"c\"\n"
               "void f(const std::string& s) {\n"
               "    if (s == TYPE_1) {}\n"
               "    else if (s == TYPE_2 || s == TYPE_3) {\n"
               "        if (s == TYPE_2) {}\n"
               "        else if (s == TYPE_3) {}\n"
               "    }\n"
               "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(const int* p, const int* e) {\n" // #14595
              "    for (; p;) {\n"
              "        if (p == e) {}\n"
              "        if (p) {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:12] -> [test.cpp:4:13]: (warning) Identical inner 'if' condition is always true. [identicalInnerCondition]\n", errout_str());

        check("int f(const int *q, const int *s) {\n" // #14711
              "    if (*q && *s)\n"
              "        return *q;\n"
              "    return 0;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int x, int y) {\n"
              "    int a[] = { x, y };\n"
              "    if (a[0] == 1) {\n"
              "        if (a[0] == 1) {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:14] -> [test.cpp:4:18]: (warning) Identical inner 'if' condition is always true. [identicalInnerCondition]\n",
                      errout_str());
    }

    void identicalConditionAfterEarlyExit() {
        check("void f(int x) {\n" // #8137
              "  if (x > 100) { return; }\n"
              "  if (x > 100) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:9] -> [test.cpp:3:9]: (warning) Identical condition 'x>100', second condition is always false [identicalConditionAfterEarlyExit]\n", errout_str());

        check("bool f(int x) {\n"
              "  if (x > 100) { return false; }\n"
              "  return x > 100;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:9] -> [test.cpp:3:12]: (warning) Identical condition and return expression 'x>100', return value is always false [identicalConditionAfterEarlyExit]\n", errout_str());

        check("void f(int x) {\n"
              "  if (x > 100) { return; }\n"
              "  if (x > 100 || y > 100) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:9] -> [test.cpp:3:9]: (warning) Identical condition 'x>100', second condition is always false [identicalConditionAfterEarlyExit]\n", errout_str());

        check("void f(int x) {\n"
              "  if (x > 100) { return; }\n"
              "  if (x > 100 && y > 100) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:9] -> [test.cpp:3:9]: (warning) Identical condition 'x>100', second condition is always false [identicalConditionAfterEarlyExit]\n", errout_str());

        check("void f(int x) {\n"
              "  if (x > 100) { return; }\n"
              "  if (abc) {}\n"
              "  if (x > 100) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:9] -> [test.cpp:4:9]: (warning) Identical condition 'x>100', second condition is always false [identicalConditionAfterEarlyExit]\n", errout_str());

        check("void f(int x) {\n"
              "  if (x > 100) { return; }\n"
              "  while (abc) { y = x; }\n"
              "  if (x > 100) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:9] -> [test.cpp:4:9]: (warning) Identical condition 'x>100', second condition is always false [identicalConditionAfterEarlyExit]\n", errout_str());

        ASSERT_THROW_INTERNAL(check("void f(int x) {\n"  // #8217 - crash for incomplete code
                                    "  if (x > 100) { return; }\n"
                                    "  X(do);\n"
                                    "  if (x > 100) {}\n"
                                    "}\n"),
                              SYNTAX);

        check("void f(const int *i) {\n"
              "  if (!i) return;\n"
              "  if (!num1tok) { *num1 = *num2; }\n"
              "  if (!i) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:7] -> [test.cpp:4:7]: (warning) Identical condition '!i', second condition is always false [identicalConditionAfterEarlyExit]\n", errout_str());

        check("void C::f(Tree &coreTree) {\n" // daca
              "  if(!coreTree.build())\n"
              "    return;\n"
              "  coreTree.dostuff();\n"
              "  if(!coreTree.build()) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("struct C { void f(const Tree &coreTree); };\n"
              "void C::f(const Tree &coreTree) {\n"
              "  if(!coreTree.build())\n"
              "    return;\n"
              "  coreTree.dostuff();\n"
              "  if(!coreTree.build()) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:6] -> [test.cpp:6:6]: (warning) Identical condition '!coreTree.build()', second condition is always false [identicalConditionAfterEarlyExit]\n", errout_str());

        check("void f(int x) {\n" // daca: labplot
              "  switch(type) {\n"
              "  case 1:\n"
              "    if (x == 0) return 1;\n"
              "    else return 2;\n"
              "  case 2:\n"
              "    if (x == 0) return 3;\n"
              "    else return 4;\n"
              "  }\n"
              "  return 0;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("static int failed = 0;\n"
              "void f() {\n"
              "  if (failed) return;\n"
              "  checkBuffer();\n"
              "  if (failed) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // daca icu
        check("void f(const uint32_t *section, int32_t  start) {\n"
              "  if(10<=section[start]) { return; }\n"
              "  if(++start<100 && 10<=section[start]) { }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // daca iqtree
        check("void readNCBITree(std::istream &in) {\n"
              "  char ch;\n"
              "  in >> ch;\n"
              "  if (ch != '|') return;\n"
              "  in >> ch;\n"
              "  if (ch != '|') {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #8924
        check("struct A {\n"
              "    void f() {\n"
              "        if (this->FileIndex >= 0) return;\n"
              "        this->FileIndex = 1 ;\n"
              "        if (this->FileIndex < 0) return;\n"
              "    }\n"
              "    int FileIndex;\n"
              "};\n");
        ASSERT_EQUALS("[test.cpp:5:29]: (style) Condition 'this->FileIndex<0' is always false [knownConditionTrueFalse]\n", errout_str());

        // #8858 - #if
        check("short Do() {\n"
              "    short ret = bar1();\n"
              "    if ( ret )\n"
              "        return ret;\n"
              "#ifdef FEATURE\n"
              "    ret = bar2();\n"
              "#endif\n"
              "    return ret;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #10456
        check("int f() {\n"
              "    int i = 0;\n"
              "    auto f = [&](bool b) { if (b) ++i; };\n"
              "    if (i) return i;\n"
              "    f(true);\n"
              "    if (i) return i;\n"
              "    return 0;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #11478
        check("struct S {\n"
              "    void run();\n"
              "    bool b = false;\n"
              "    const std::function<void(S&)> f;\n"
              "};\n"
              "void S::run() {\n"
              "    while (true) {\n"
              "        if (b)\n"
              "            return;\n"
              "        f(*this);\n"
              "        if (b)\n"
              "            return;\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
    }

    void innerConditionModified() {
        check("void f(int x, int y) {\n"
              "  if (x == 0) {\n"
              "    x += y;\n"
              "    if (x == 0) {}\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int x) {\n"
              "  if (x == 0) {\n"
              "    x += y;\n"
              "    if (x == 1) {}\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int * x, int * y) {\n"
              "  if (x[*y] == 0) {\n"
              "    (*y)++;\n"
              "    if (x[*y] == 0) {}\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void g(int[]);\n" // #14724
              "void f(int a[]) {\n"
              "    if (a[0] == 1) {\n"
              "        g(a);\n"
              "        if (a[0] == 1) {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
    }

    void overlappingInnerCondition() {
        check("void f(int x) {\n"
              "    if (x == 1) {\n"
              "        if (x & 7) {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:11] -> [test.cpp:3:15]: (warning) Overlapping inner 'if' condition is always true. [overlappingInnerCondition]\n", errout_str());

        check("void f(int x) {\n"
              "    if (x & 7) {\n"
              "        if (x == 1) {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
    }

    // clarify conditions with = and comparison
    void clarifyCondition1() {
        check("void f() {\n"
              "    if (x = b() < 0) {}\n" // don't simplify and verify this code
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:8]: (style) Suspicious condition (assignment + comparison); Clarify expression with parentheses. [clarifyCondition]\n", errout_str());

        check("void f(int i) {\n"
              "    for (i = 0; i < 10; i++) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f() {\n"
              "    x = a<int>(); if (x) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f() {\n"
              "    if (x = b < 0 ? 1 : 2) {}\n" // don't simplify and verify this code
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f() {\n"
              "    int y = rand(), z = rand();\n"
              "    if (y || (!y && z));\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:11]: (style) Redundant condition: !y. 'y || (!y && z)' is equivalent to 'y || z' [redundantCondition]\n", errout_str());

        check("void f() {\n"
              "    int y = rand(), z = rand();\n"
              "    if (y || !y && z);\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:11]: (style) Redundant condition: !y. 'y || (!y && z)' is equivalent to 'y || z' [redundantCondition]\n", errout_str());

        check("void f() {\n"
              "    if (!a || a && b) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:12]: (style) Redundant condition: a. '!a || (a && b)' is equivalent to '!a || b' [redundantCondition]\n", errout_str());


        check("void f(const Token *tok) {\n"
              "    if (!tok->next()->function() ||\n"
              "        (tok->next()->function() && tok->next()->function()->isConstructor()));\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:34]: (style) Redundant condition: tok->next()->function(). '!A || (A && B)' is equivalent to '!A || B' [redundantCondition]\n", errout_str());

        check("void f() {\n"
              "    if (!tok->next()->function() ||\n"
              "        (!tok->next()->function() && tok->next()->function()->isConstructor()));\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f() {\n"
              "    if (!tok->next()->function() ||\n"
              "        (!tok2->next()->function() && tok->next()->function()->isConstructor()));\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(const Token *tok) {\n"
              "    if (!tok->next(1)->function(1) ||\n"
              "        (tok->next(1)->function(1) && tok->next(1)->function(1)->isConstructor()));\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:36]: (style) Redundant condition: tok->next(1)->function(1). '!A || (A && B)' is equivalent to '!A || B' [redundantCondition]\n", errout_str());

        check("void f() {\n"
              "    if (!tok->next()->function(1) ||\n"
              "        (tok->next()->function(2) && tok->next()->function()->isConstructor()));\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f() {\n"
              "   int y = rand(), z = rand();\n"
              "   if (y==0 || y!=0 && z);\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:13]: (style) Redundant condition: y!=0. 'y==0 || (y!=0 && z)' is equivalent to 'y==0 || z' [redundantCondition]\n", errout_str());

        check("void f() {\n"
              "  if (x>0 || (x<0 && y)) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // Test Token::expressionString, TODO move this test
        check("void f() {\n"
              "  if (!dead || (dead && (*it).ticks > 0)) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:13]: (style) Redundant condition: dead. '!dead || (dead && (*it).ticks>0)' is equivalent to '!dead || (*it).ticks>0' [redundantCondition]\n", errout_str());

        check("void f() {\n"
              "  if (!x || (x && (2>(y-1)))) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:10]: (style) Redundant condition: x. '!x || (x && 2>(y-1))' is equivalent to '!x || 2>(y-1)' [redundantCondition]\n", errout_str());

        check("void f(bool a, bool b) {\n"
              "    if (a || (a && b)) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:11]: (style) Redundant condition: a. 'a || (a && b)' is equivalent to 'a' [redundantCondition]\n", errout_str());

        check("void f(bool a, bool b) {\n"
              "    if (a && (a || b)) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:11]: (style) Redundant condition: a. 'a && (a || b)' is equivalent to 'a' [redundantCondition]\n", errout_str());
    }

    // clarify conditions with bitwise operator and comparison
    void clarifyCondition2() {
        check("void f() {\n"
              "    if (x & 3 == 2) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:8]: (style) Suspicious condition (bitwise operator + comparison); Clarify expression with parentheses. [clarifyCondition]\n"
                      "[test.cpp:2:11]: (style) Boolean result is used in bitwise operation. Clarify expression with parentheses. [clarifyCondition]\n"
                      "[test.cpp:2:11]: (style) Condition 'x&3==2' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void f() {\n"
              "    if (a & fred1.x == fred2.y) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:8]: (style) Suspicious condition (bitwise operator + comparison); Clarify expression with parentheses. [clarifyCondition]\n"
                      "[test.cpp:2:11]: (style) Boolean result is used in bitwise operation. Clarify expression with parentheses. [clarifyCondition]\n"
                      , errout_str());
    }

    // clarify condition that uses ! operator and then bitwise operator
    void clarifyCondition3() {
        check("void f(int w) {\n"
              "    if(!w & 0x8000) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:11]: (style) Boolean result is used in bitwise operation. Clarify expression with parentheses. [clarifyCondition]\n", errout_str());

        check("void f(int w) {\n"
              "    if((!w) & 0x8000) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f() {\n"
              "    if (x == foo() & 2) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:20]: (style) Boolean result is used in bitwise operation. Clarify expression with parentheses. [clarifyCondition]\n", errout_str());

        check("void f() {\n"
              "    if (2 & x == foo()) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:11]: (style) Boolean result is used in bitwise operation. Clarify expression with parentheses. [clarifyCondition]\n", errout_str());

        check("void f() {\n"
              "    if (2 & (x == foo())) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(std::list<int> &ints) { }\n");
        ASSERT_EQUALS("", errout_str());

        check("void f() { A<x &> a; }\n");
        ASSERT_EQUALS("", errout_str());

        check("void f() { a(x<y|z,0); }\n", dinit(CheckOptions, $.cpp = false));  // language is c => there are never templates
        ASSERT_EQUALS("[test.c:1:17]: (style) Boolean result is used in bitwise operation. Clarify expression with parentheses. [clarifyCondition]\n", errout_str());

        check("class A<B&,C>;\n");
        ASSERT_EQUALS("", errout_str());

        check("void f() {\n"
              "    if (result != (char *)&inline_result) { }\n" // don't simplify and verify cast
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #8495
        check("void f(bool a, bool b) {\n"
              "    C & a & b;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
    }

    void clarifyCondition4() { // ticket #3110
        check("typedef double SomeType;\n"
              "typedef std::pair<std::string,SomeType> PairType;\n"
              "struct S\n"
              "{\n"
              "     bool operator()\n"
              "         ( PairType const & left\n"
              "         , PairType const & right) const\n"
              "     {\n"
              "         return left.first < right.first;\n"
              "     }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
    }

    void clarifyCondition5() { // ticket #3609 (using | in template instantiation)
        check("template<bool B> struct CWinTraits;\n"
              "CWinTraits<WS_CHILD|WS_VISIBLE>::GetWndStyle(0);\n");
        ASSERT_EQUALS("", errout_str());
    }

    void clarifyCondition6() {
        check("template<class Y>\n"
              "SharedPtr& operator=( SharedPtr<Y> const & r ) {\n"
              "    px = r.px;\n"
              "    return *this;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
    }

    void clarifyCondition7() {
        // Ensure that binary and unary &, and & in declarations are distinguished properly
        check("void f(bool error) {\n"
              "    bool & withoutSideEffects=found.first->second;\n" // Declaring a reference to a boolean; & is no operator at all
              "    execute(secondExpression, &programMemory, &result, &error);\n" // Unary &
              "}\n");
        ASSERT_EQUALS("", errout_str());
    }

    void clarifyCondition8() {
        // don't warn when boolean result comes from function call, array index, etc
        // the operator precedence is not unknown then
        check("bool a();\n"
              "bool f(bool b) {\n"
              "    return (a() & b);\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("bool f(bool *a, bool b) {\n"
              "    return (a[10] & b);\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("struct A { bool a; };\n"
              "bool f(struct A a, bool b) {\n"
              "    return (a.a & b);\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("struct A { bool a; };\n"
              "bool f(struct A a, bool b) {\n"
              "    return (A::a & b);\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
    }

    void testBug5895() {
        check("void png_parse(uint64_t init, int buf_size) {\n"
              "    if (init == 0x89504e470d0a1a0a || init == 0x8a4d4e470d0a1a0a)\n"
              "        ;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
    }

    void testBug5309() {
        check("extern uint64_t value;\n"
              "void foo() {\n"
              "    if( ( value >= 0x7ff0000000000001ULL )\n"
              "            && ( value <= 0x7fffffffffffffffULL ) );\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
    }

    void alwaysTrue() {

        check("void f(const struct S *s) {\n" //#8196
              "  int x1 = s->x;\n"
              "  int x2 = s->x;\n"
              "  if (x1 == 10 && x2 == 10) {}\n" // <<
              "}\n");
        ASSERT_EQUALS("[test.cpp:4:10] -> [test.cpp:4:22]: (style) Condition 'x2==10' is always true [knownConditionTrueFalse]\n", errout_str());

        check("void f ()\n"// #8220
              "{\n"
              "    int a;\n"
              "    int b = 0;\n"
              "    int ret;\n"
              " \n"
              "    a = rand();\n"
              "    while (((0 < a) && (a < 2)) && ((8 < a) && (a < 10))) \n"
              "    {\n"
              "        b += a;\n"
              "        a ++;\n"
              "    }\n"
              "    ret = b;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:8:27] -> [test.cpp:8:40]: (style) Condition '8<a' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void f() {\n" // #4842
              "  int x = 0;\n"
              "  if (a) { return; }\n" // <- this is just here to fool simplifyKnownVariabels
              "  if (!x) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:4:7]: (style) Condition '!x' is always true [knownConditionTrueFalse]\n", errout_str());

        check("bool f(int x) {\n"
              "  if(x == 0) { x++; return x == 0; }\n"
              "  return false;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f() {\n" // #6898 (Token::expressionString)
              "  int x = 0;\n"
              "  A(x++ == 1);\n"
              "  A(x++ == 2);\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f() {\n"
              "  int x = 0;\n"
              "  if (x++ == 1) {}\n" // <- no warning as there is a side effect
              "  if (x++ == 2) {}\n" // <- no warning as there is a side effect
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("bool foo(int bar) {\n"
              "  bool ret = false;\n"
              "  if (bar == 1)\n"
              "    return ret;\n" // <- #9326 - FP condition is always false
              "  if (bar == 2)\n"
              "    ret = true;\n"
              "  return ret;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f1(const std::string &s) { if(s.empty()) if(s.size() == 0) {}}\n");
        ASSERT_EQUALS("[test.cpp:1:43] -> [test.cpp:1:59]: (style) Condition 's.size()==0' is always true [knownConditionTrueFalse]\n", errout_str());

        check("void f() {\n"
              "   int buf[42];\n"
              "   if( buf != 0) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:12]: (style) Condition 'buf!=0' is always true [knownConditionTrueFalse]\n", errout_str()); // #8924

        check("void f() {\n"
              "   int buf[42];\n"
              "   if( !buf ) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:8]: (style) Condition '!buf' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void f() {\n"
              "   int buf[42];\n"
              "   bool b = buf;\n"
              "   if( b ) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:4:8]: (style) Condition 'b' is always true [knownConditionTrueFalse]\n", errout_str());

        check("void f() {\n"
              "   int buf[42];\n"
              "   bool b = buf;\n"
              "   if( !b ) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:4:8]: (style) Condition '!b' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void f() {\n"
              "   int buf[42];\n"
              "   int * p = nullptr;\n"
              "   if( buf == p ) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:4:12]: (style) Condition 'buf==p' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void f(bool x) {\n"
              "   int buf[42];\n"
              "   if( buf || x ) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:8]: (style) Condition 'buf' is always true [knownConditionTrueFalse]\n", errout_str());

        check("void f(int * p) {\n"
              "   int buf[42];\n"
              "   if( buf == p ) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f() {\n"
              "   int buf[42];\n"
              "   int p[42];\n"
              "   if( buf == p ) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f() {\n"
              "   int buf[42];\n"
              "   if( buf == 1) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("std::string a[3];\n" // #15065
              "void f() {\n"
              "   if (a) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:8]: (style) Condition 'a' is always true [knownConditionTrueFalse]\n", errout_str());

        // Avoid FP when condition comes from macro
        check("#define NOT !\n"
              "void f() {\n"
              "  int x = 0;\n"
              "  if (a) { return; }\n" // <- this is just here to fool simplifyKnownVariabels
              "  if (NOT x) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("#define M  x != 0\n"
              "void f() {\n"
              "  int x = 0;\n"
              "  if (a) { return; }\n" // <- this is just here to fool simplifyKnownVariabels
              "  if (M) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("#define IF(X)  if (X && x())\n"
              "void f() {\n"
              "  IF(1) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // Avoid FP for sizeof condition
        check("void f() {\n"
              "  if (sizeof(char) != 123) {}\n"
              "  if (123 != sizeof(char)) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f() {\n"
              "  int x = 123;\n"
              "  if (sizeof(char) != x) {}\n"
              "  if (x != sizeof(char)) {}\n"
              "}\n");
        TODO_ASSERT_EQUALS("[test.cpp:3]: (style) Condition 'sizeof(char)!=x' is always true\n"
                           "[test.cpp:4]: (style) Condition 'x!=sizeof(char)' is always true\n", "", errout_str());

        // Don't warn in assertions. Condition is often 'always true' by intention.
        // If platform,defines,etc cause an 'always false' assertion then that is not very dangerous neither
        check("void f() {\n"
              "  int x = 0;\n"
              "  assert(x == 0);\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #9363 - do not warn about value passed to function
        check("void f(bool b) {\n"
              "    if (b) {\n"
              "        if (bar(!b)) {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());


        // #7783  FP knownConditionTrueFalse on assert(0 && "message")
        check("void foo(int x) {\n"
              "    if (x<0)\n"
              "    {\n"
              "        assert(0 && \"bla\");\n"
              "        ASSERT(0 && \"bla\");\n"
              "        assert_foo(0 && \"bla\");\n"
              "        ASSERT_FOO(0 && \"bla\");\n"
              "        assert((int)(0==0));\n"
              "        assert((int)(0==0) && \"bla\");\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #7750 char literals in boolean expressions
        check("void f() {\n"
              "  if('a'){}\n"
              "  if(L'b'){}\n"
              "  if(1 && 'c'){}\n"
              "  int x = 'd' ? 1 : 2;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #8206 - knownCondition always false
        check("void f(int i)\n"
              "{\n"
              "        if(i > 4)\n"
              "          for( int x = 0; i < 3; ++x){}\n" // <<
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:14] -> [test.cpp:4:29]: (style) Condition 'i<3' is always false [knownConditionTrueFalse]\n", errout_str());

        // Skip literals
        check("void f() { if(true) {} }\n");
        ASSERT_EQUALS("", errout_str());

        check("void f() { if(false) {} }\n");
        ASSERT_EQUALS("", errout_str());

        check("void f() { if(!true) {} }\n");
        ASSERT_EQUALS("", errout_str());

        check("void f() { if(!false) {} }\n");
        ASSERT_EQUALS("", errout_str());

        check("void f() { if(0) {} }\n");
        ASSERT_EQUALS("", errout_str());

        check("void f() { if(1) {} }\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int i) {\n"
              "    bool b = false;\n"
              "    if (i == 0) b = true;\n"
              "    else if (!b && i == 1) {}\n"
              "    if (b)\n"
              "    {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:4:14]: (style) Condition '!b' is always true [knownConditionTrueFalse]\n", errout_str());

        check("bool f() { return nullptr; }\n");
        ASSERT_EQUALS("", errout_str());

        check("enum E { A };\n"
              "bool f() { return A; }\n");
        ASSERT_EQUALS("", errout_str());

        check("bool f() {\n"
              "    const int x = 0;\n"
              "    return x;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("int f(void){return 1/abs(10);}\n");
        ASSERT_EQUALS("", errout_str());

        check("bool f() {\n"
              "    int x = 0;\n"
              "    return x;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("bool f() {\n"
              "    const int a = 50;\n"
              "    const int b = 52;\n"
              "    return a+b;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("int f() {\n"
              "    int a = 50;\n"
              "    int b = 52;\n"
              "    a++;\n"
              "    b++;\n"
              "    return a+b;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("bool& g();\n"
              "bool f() {\n"
              "    bool & b = g();\n"
              "    b = false;\n"
              "    return b;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("struct A {\n"
              "    bool b;\n"
              "    bool f() {\n"
              "        b = false;\n"
              "        return b;\n"
              "    }\n"
              "};\n");
        ASSERT_EQUALS("", errout_str());

        check("bool f(long maxtime) {\n"
              "  if (std::time(0) > maxtime)\n"
              "    return std::time(0) > maxtime;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void foo(double param) {\n"
              "  while(bar()) {\n"
              "    if (param<0.)\n"
              "       return;\n"
              "  }\n"
              "  if (param<0.)\n"
              "    return;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void foo(int i) {\n"
              "  if (i==42)\n"
              "  {\n"
              "    bar();\n"
              "  }\n"
              "  if (cond && (42==i))\n"
              "    return;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // 8842 crash
        check("class a {\n"
              "  int b;\n"
              "  c(b);\n"
              "  void f() {\n"
              "    if (b) return;\n"
              "  }\n"
              "};\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(const char* x, const char* t) {\n"
              "    if (!(strcmp(x, y) == 0)) { return; }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(const int a[]){ if (a == 0){} }\n");
        ASSERT_EQUALS("", errout_str());

        check("struct S {\n"
              "  bool operator<(const S&);\n"
              "};\n"
              "int main() {\n"
              "  S s;\n"
              "  bool c = s<s;\n"
              "  if (c) return 0;\n"
              "  else return 42;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("long g(bool unknown, int& result) {\n"
              "    long ret = 0;\n"
              "    bool f = false;\n"
              "    f = f || unknown;\n"
              "    f ? result = 42 : ret = -1;\n"
              "    return ret;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:4:9]: (style) Condition 'f' is always false [knownConditionTrueFalse]\n", errout_str());

        check("int f(void *handle) {\n"
              "    if (!handle) return 0;\n"
              "    if (handle) return 1;\n"
              "    else return 0;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:9] -> [test.cpp:3:9]: (style) Condition 'handle' is always true [knownConditionTrueFalse]\n", errout_str());

        check("int f(void *handle) {\n"
              "    if (handle == 0) return 0;\n"
              "    if (handle) return 1;\n"
              "    else return 0;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:16] -> [test.cpp:3:9]: (style) Condition 'handle' is always true [knownConditionTrueFalse]\n", errout_str());

        check("int f(void *handle) {\n"
              "    if (handle != 0) return 0;\n"
              "    if (handle) return 1;\n"
              "    else return 0;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:16] -> [test.cpp:3:9]: (warning) Identical condition 'handle!=0', second condition is always false [identicalConditionAfterEarlyExit]\n", errout_str());

        check("int f(void *handle) {\n"
              "    if (handle != nullptr) return 0;\n"
              "    if (handle) return 1;\n"
              "    else return 0;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:16] -> [test.cpp:3:9]: (warning) Identical condition 'handle!=nullptr', second condition is always false [identicalConditionAfterEarlyExit]\n", errout_str());

        check("void f(const char* p) {\n" // #13716
              "    if (!p) {}\n"
              "    if (p == NULL) {}\n"
              "    if (p == nullptr) {}\n"
              "    if (p == 0) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:9] -> [test.cpp:3:11]: (style) The if condition is the same as the previous if condition [duplicateCondition]\n",
                      errout_str());

        check("int f(const char* p) {\n" // #13717
              "    if (p) {}\n"
              "    else if (!p) {}\n"
              "    else if (p == NULL) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:9] -> [test.cpp:3:14]: (style) Expression is always true because 'else if' condition is opposite to previous condition at line 2. [multiCondition]\n"
                      "[test.cpp:4:16]: (style) Expression is always false because 'else if' condition matches previous condition at line 3. [multiCondition]\n",
                      errout_str());

        check("void f(void* x, void* y) {\n"
              "    if (x == nullptr && y == nullptr)\n"
              "        return;\n"
              "    if (x == nullptr || y == nullptr)\n"
              "        return;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void* g();\n"
              "void f(void* a, void* b) {\n"
              "    while (a) {\n"
              "        a = g();\n"
              "        if (a == b)\n"
              "            break;\n"
              "    }\n"
              "    if (a) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void* g();\n"
              "void f(void* a, void* b) {\n"
              "    while (a) {\n"
              "        a = g();\n"
              "    }\n"
              "    if (a) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:12] -> [test.cpp:6:9]: (style) Condition 'a' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void f(int * x, bool b) {\n"
              "    if (!x && b) {}\n"
              "    else if (x) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f() {\n"
              "    const std::string x=\"xyz\";\n"
              "    if(!x.empty()){}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:8]: (style) Condition '!x.empty()' is always true [knownConditionTrueFalse]\n", errout_str());

        check("std::string g();\n"
              "void f() {\n"
              "    const std::string msg = g();\n"
              "    if(!msg.empty()){}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int *array, int size ) {\n"
              "    for(int i = 0; i < size; ++i) {\n"
              "        if(array == 0)\n"
              "            continue;\n"
              "        if(array){}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:18] -> [test.cpp:5:12]: (style) Condition 'array' is always true [knownConditionTrueFalse]\n", errout_str());

        check("void f(int *array, int size ) {\n"
              "    for(int i = 0; i < size; ++i) {\n"
              "        if(array == 0)\n"
              "            continue;\n"
              "        else if(array){}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:18] -> [test.cpp:5:17]: (style) Condition 'array' is always true [knownConditionTrueFalse]\n", errout_str());

        // #9277
        check("int f() {\n"
              "    constexpr bool x = true;\n"
              "    if constexpr (x)\n"
              "        return 0;\n"
              "    else\n"
              "        return 1;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #9954
        check("void f() {\n"
              "    const size_t a(8 * sizeof(short));\n"
              "    const size_t b(8 * sizeof(int));\n"
              "    if constexpr (a == 16 && b == 16) {}\n"
              "    else if constexpr (a == 16 && b == 32) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #9319
        check("struct S {\n"
              "  int a;\n"
              "  int b;\n"
              "};\n"
              "void g(S s, bool& x);\n"
              "void f() {\n"
              "  bool x = false;\n"
              "  g({0, 1}, x);\n"
              "  if (x) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #9318
        check("class A {};\n"
              "class B : public A {};\n"
              "void f(A* x) {\n"
              "  if (!x)\n"
              "    return;\n"
              "  auto b = dynamic_cast<B*>(x);\n"
              "  if (b) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("int foo() {\n"
              "    auto x = getX();\n"
              "    if (x == nullptr)\n"
              "        return 1;\n"
              "    auto y = dynamic_cast<Y*>(x)\n"
              "    if (y == nullptr)\n"
              "        return 2;\n"
              "    return 3;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // handleKnownValuesInLoop
        check("bool g();\n"
              "void f(bool x) {\n"
              "    if (x) while(x) x = g();\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // isLikelyStream
        check("void f(std::istringstream& iss) {\n"
              "   std::string x;\n"
              "   while (iss) {\n"
              "       iss >> x;\n"
              "       if (!iss) break;\n"
              "   }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #9332
        check("struct A { void* g(); };\n"
              "void f() {\n"
              "    A a;\n"
              "    void* b = a.g();\n"
              "    if (!b) return;\n"
              "    void* c = a.g();\n"
              "    if (!c) return;\n"
              "    bool compare = c == b;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #9361
        check("void f(char c) {\n"
              "    if (c == '.') {}\n"
              "    else if (isdigit(c) != 0) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #9351
        check("int f(int x) {\n"
              "    const bool b = x < 42;\n"
              "    if(b) return b?0:-1;\n"
              "    return 42;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:8] -> [test.cpp:3:18]: (style) Condition 'b' is always true [knownConditionTrueFalse]\n", errout_str());

        // #9362
        check("uint8_t g();\n"
              "void f() {\n"
              "    const uint8_t v = g();\n"
              "    if((v != 0x00)) {\n"
              "        if( (v & 0x01) == 0x00) {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #9367
        check("void f(long x) {\n"
              "    if (x <= 0L)\n"
              "        return;\n"
              "    if (x % 360L == 0)\n"
              "        return;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("int f(int a, int b) {\n"
              "    static const int x = 10;\n"
              "    return x == 1 ? a : b;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("const bool x = false;\n"
              "void f() {\n"
              "    if (x) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("const bool x = false;\n"
              "void f() {\n"
              "    if (!x) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #9709
        check("void f(int a) {\n"
              "    bool ok = false;\n"
              "    const char * r = nullptr;\n"
              "    do_something(&r);\n"
              "    if (r != nullptr)\n"
              "        ok = a != 0;\n"
              "    if (ok) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #9816
        check("bool g();\n"
              "void f() {\n"
              "    bool b = false;\n"
              "    do {\n"
              "        do {\n"
              "            if (g())\n"
              "                break;\n"
              "            b = true;\n"
              "        } while(false);\n"
              "    } while(!b);\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #9865
        check("void f(const std::string &s) {\n"
              "    for (std::string::const_iterator it = s.begin(); it != s.end(); ++it) {\n"
              "        const unsigned char c = static_cast<unsigned char>(*it);\n"
              "        if (c == '0') {}\n"
              "        else if ((c == 'a' || c == 'A')\n"
              "                 || (c == 'b' || c == 'B')) {}\n"
              "        else {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #9711
        check("int main(int argc, char* argv[]) {\n"
              "  int foo = 0;\n"
              "  struct option options[] = {\n"
              "    {\"foo\", no_argument, &foo, \'f\'},\n"
              "    {NULL, 0, NULL, 0},\n"
              "  };\n"
              "  getopt_long(argc, argv, \"f\", options, NULL);\n"
              "  if (foo) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // TODO: if (!v) is a known condition as well
        check("struct a {\n"
              "  int *b();\n"
              "};\n"
              "bool g(a c, a* d) {\n"
              "  a *v, *e = v = &c;\n"
              "  if (!v)\n"
              "    return true;\n"
              "  int *f = v->b();\n"
              "  if (f)\n"
              "    v = nullptr;\n"
              "  if (v == nullptr && e) {}\n"
              "  return d;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:11:23]: (style) Condition 'e' is always true [knownConditionTrueFalse]\n", errout_str());

        // #10037
        check("struct a {\n"
              "    int* p;\n"
              "};\n"
              "void g(a*);\n"
              "void f() {\n"
              "    struct a b;\n"
              "    uint32_t p = (uint32_t) -1;\n"
              "    b.p = (void *) &p;\n"
              "    int r = g(&b);\n"
              "    if (r == 0)\n"
              "        if (p != (uint32_t) -1) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #9890
        check("int g(int);\n"
              "bool h(int*);\n"
              "int f(int *x) {\n"
              "    int y = g(0);\n"
              "    if (!y) {\n"
              "        if (h(x)) {\n"
              "            y = g(1);\n"
              "            if (y) {}\n"
              "            return 0;\n"
              "        }\n"
              "        if (!y) {}\n"
              "    }\n"
              "    return 0;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:5:9] -> [test.cpp:11:13]: (style) Condition '!y' is always true [knownConditionTrueFalse]\n", errout_str());

        // #10134
        check("bool foo(bool b);\n"
              "bool thud(const std::vector<std::wstring>& Arr, const std::wstring& Str) {\n"
              "  if (Arr.empty() && Str.empty())\n"
              "    return false;\n"
              "  bool OldFormat = Arr.empty() && !Str.empty();\n"
              "  if (OldFormat)\n"
              "    return foo(OldFormat);\n"
              "  return false;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #10208
        check("bool GetFirst(std::string &first);\n"
              "bool GetNext(std::string &next);\n"
              "void g(const std::string& name);\n"
              "void f() {\n"
              "  for (std::string name; name.empty() ? GetFirst(name) : GetNext(name);)\n"
              "    g(name);\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("bool GetFirst(std::string &first);\n"
              "bool GetNext(std::string &next);\n"
              "void g(const std::string& name);\n"
              "void f() {\n"
              "  for (std::string name{}; name.empty() ? GetFirst(name) : GetNext(name);)\n"
              "    g(name);\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("bool GetFirst(std::string &first);\n"
              "bool GetNext(std::string &next);\n"
              "void g(const std::string& name);\n"
              "void f() {\n"
              "  for (std::string name{'a', 'b'}; name.empty() ? GetFirst(name) : GetNext(name);)\n"
              "    g(name);\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("bool GetFirst(const std::string &first);\n"
              "bool GetNext(const std::string &next);\n"
              "void g(const std::string& name);\n"
              "void f() {\n"
              "  for (std::string name; name.empty() ? GetFirst(name) : GetNext(name);)\n"
              "    g(name);\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:5:36]: (style) Condition 'name.empty()' is always true [knownConditionTrueFalse]\n", errout_str());

        // #10278
        check("void foo(unsigned int x) {\n"
              "    if ((100 - x) > 0) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #10298
        check("void foo(unsigned int x) {\n"
              "    if (x == -1) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #10121
        check("struct AB {\n"
              "    int a;\n"
              "};\n"
              "struct ABC {\n"
              "    AB* ab;\n"
              "};\n"
              "void g(ABC*);\n"
              "int f(struct ABC *abc) {\n"
              "    int err = 0;\n"
              "    AB *ab = abc->ab;\n"
              "    if (ab->a == 123){\n"
              "        g(abc);\n"
              "        if (ab->a != 123) {\n"
              "            err = 1;\n"
              "        }\n"
              "    }\n"
              "    return err;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #10323
        check("void foo(int x) {\n"
              "    if(x)\n"
              "        if(x == 1) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void foo(int x) {\n"
              "    if(x) {}\n"
              "    else\n"
              "        if(x == 1) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:8] -> [test.cpp:4:14]: (style) Condition 'x==1' is always false [knownConditionTrueFalse]\n", errout_str());

        // do not report both unsignedLessThanZero and knownConditionTrueFalse
        check("void foo(unsigned int max) {\n"
              "    unsigned int num = max - 1;\n"
              "    if (num < 0) {}\n" // <- do not report knownConditionTrueFalse
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #10297
        check("void foo(size_t len, int start) {\n"
              "    if (start < 0) {\n"
              "        start = len+start;\n"
              "        if (start < 0) {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #10362
        check("int tok;\n"
              "void next();\n"
              "void parse_attribute() {\n"
              "    if (tok == '(') {\n"
              "        int parenthesis = 0;\n"
              "        do {\n"
              "            if (tok == '(')\n"
              "                parenthesis++;\n"
              "            else if (tok == ')')\n"
              "                parenthesis--;\n"
              "            next();\n"
              "        } while (parenthesis && tok != -1);\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #7843
        check("void f(int i) {\n"
              "    if(abs(i) == -1) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:15]: (style) Condition 'abs(i)==-1' is always false [knownConditionTrueFalse]\n", errout_str());

        // #7844
        check("void f(int i) {\n"
              "    if(i > 0 && abs(i) == i) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:24]: (style) Condition 'abs(i)==i' is always true [knownConditionTrueFalse]\n", errout_str());

        check("void f(int i) {\n"
              "    if(i < 0 && abs(i) == i) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:10] -> [test.cpp:2:24]: (style) Condition 'abs(i)==i' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void f(int i) {\n"
              "    if(i > -3 && abs(i) == i) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #9948
        check("bool f(bool a, bool b) {\n"
              "    return a || ! b || ! a;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:12] -> [test.cpp:2:24]: (style) Condition '!a' is always true [knownConditionTrueFalse]\n", errout_str());

        // #10148
        check("void f(int i) {\n"
              "    if (i >= 64) {}\n"
              "    else if (i >= 32) {\n"
              "        i &= 31;\n"
              "        if (i == 0) {}\n"
              "        else {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #10548
        check("void f() {\n"
              "    int i = 0;\n"
              "    do {} while (i++ == 0);\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #10582
        check("static void fun(message_t *message) {\n"
              "    if (message->length >= 1) {\n"
              "        switch (data[0]) {}\n"
              "    }\n"
              "    uint8_t d0 = message->length > 0 ? data[0] : 0xff;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #8266
        check("void f(bool b) {\n"
              "    if (b)\n"
              "        return;\n"
              "    if (g(&b) || b)\n"
              "        return;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #9720
        check("bool bar(int &);\n"
              "void f(int a, int b) {\n"
              "    if (a + b == 3)\n"
              "        return;\n"
              "    if (bar(a) && (a + b == 3)) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #10437
        check("void f() {\n"
              "  Obj* PObj = nullptr;\n"
              "  bool b = false;\n"
              "  if (GetObj(PObj) && PObj != nullptr)\n"
              "    b = true;\n"
              "  if (b) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #10223
        check("static volatile sig_atomic_t is_running;\n"
              "static void handler(int signum) {\n"
              "    is_running = 0;\n"
              "}\n"
              "void f() {\n"
              "    signal(SIGINT, &handler);\n"
              "    is_running = 1;\n"
              "    while (is_running) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #10659
        check("auto func(const std::tuple<int, int>& t) {\n"
              "  auto& [foo, bar] = t;\n"
              "  std::cout << foo << bar << std::endl;\n"
              "  return foo < bar;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #10484
        check("void f() {\n"
              "    static bool init = true;\n"
              "    if (init)\n"
              "        init = false;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:4:14] -> [test.cpp:3:9]: (style) The statement 'if (init) init=false' is logically equivalent to 'init=false'. [duplicateConditionalAssign]\n", errout_str());

        check("void f() {\n"
              "    static bool init(true);\n"
              "    if (init)\n"
              "        init = false;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:4:14] -> [test.cpp:3:9]: (style) The statement 'if (init) init=false' is logically equivalent to 'init=false'. [duplicateConditionalAssign]\n", errout_str());

        check("void f() {\n"
              "    static bool init{ true };\n"
              "    if (init)\n"
              "        init = false;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:4:14] -> [test.cpp:3:9]: (style) The statement 'if (init) init=false' is logically equivalent to 'init=false'. [duplicateConditionalAssign]\n", errout_str());

        // #10248
        check("void f() {\n"
              "    static int var(1);\n"
              "    if (var == 1) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f() {\n"
              "    static int var{ 1 };\n"
              "    if (var == 1) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void Fun();\n"
              "using Fn = void (*)();\n"
              "void f() {\n"
              "    static Fn logger = nullptr;\n"
              "    if (logger == nullptr)\n"
              "        logger = Fun;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void Fun();\n"
              "using Fn = void (*)();\n"
              "void f() {\n"
              "    static Fn logger(nullptr);\n"
              "    if (logger == nullptr)\n"
              "        logger = Fun;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void Fun();\n"
              "using Fn = void (*)();\n"
              "void f() {\n"
              "    static Fn logger{ nullptr };\n"
              "    if (logger == nullptr)\n"
              "        logger = Fun;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void Fun();\n"
              "typedef void (*Fn)();\n"
              "void f() {\n"
              "    static Fn logger = nullptr;\n"
              "    if (logger == nullptr)\n"
              "        logger = Fun;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void Fun();\n"
              "typedef void (*Fn)();\n"
              "void f() {\n"
              "    static Fn logger(nullptr);\n"
              "    if (logger == nullptr)\n"
              "        logger = Fun;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void Fun();\n"
              "typedef void (*Fn)();\n"
              "void f() {\n"
              "    static Fn logger{ nullptr };\n"
              "    if (logger == nullptr)\n"
              "        logger = Fun;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #9256
        check("bool f() {\n"
              "    bool b = false;\n"
              "    b = true;\n"
              "    return b;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #10702
        check("struct Object {\n"
              "  int _count=0;\n"
              "   void increment() { ++_count;}\n"
              "   auto get() const { return _count; }\n"
              "};\n"
              "struct Modifier {\n"
              "Object & _object;\n"
              "  explicit Modifier(Object & object) : _object(object) {}\n"
              "  void do_something() { _object.increment(); }\n"
              "};\n"
              "struct Foo {\n"
              "  Object _object;\n"
              "  void foo() {\n"
              "    Modifier mod(_object);\n"
              "    if (_object.get()>0)\n"
              "      return;\n"
              "    mod.do_something();\n"
              "    if (_object.get()>0)\n"
              "      return;\n"
              "  }\n"
              "};\n");
        ASSERT_EQUALS("", errout_str());

        check("struct Object {\n"
              "  int _count=0;\n"
              "   auto get() const;\n"
              "};\n"
              "struct Modifier {\n"
              "Object & _object;\n"
              "  explicit Modifier(Object & object);\n"
              "  void do_something();\n"
              "};\n"
              "struct Foo {\n"
              "  Object _object;\n"
              "  void foo() {\n"
              "    Modifier mod(_object);\n"
              "    if (_object.get()>0)\n"
              "      return;\n"
              "    mod.do_something();\n"
              "    if (_object.get()>0)\n"
              "      return;\n"
              "  }\n"
              "};\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(const uint32_t u) {\n"
              "	const uint32_t v = u < 4;\n"
              "	if (v) {\n"
              "		const uint32_t w = v < 2;\n"
              "		if (w) {}\n"
              "	}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:5:7]: (style) Condition 'w' is always true [knownConditionTrueFalse]\n",
                      errout_str());

        check("void f(double d) {\n" // #10792
              "    if (d != 0) {\n"
              "        int i = (int)d;\n"
              "        if (i == 0) {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(double d) {\n"
              "    if (0 != d) {\n"
              "        int i = (int)d;\n"
              "        if (i == 0) {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("struct A { double d; }\n"
              "void f(A a) {\n"
              "    if (a.d != 0) {\n"
              "        int i = a.d;\n"
              "        if (i == 0) {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f() {\n"
              "    if(strlen(\"abc\") == 3) {;}\n"
              "    if(strlen(\"abc\") == 1) {;}\n"
              "    if(wcslen(L\"abc\") == 3) {;}\n"
              "    if(wcslen(L\"abc\") == 1) {;}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:22]: (style) Condition 'strlen(\"abc\")==3' is always true [knownConditionTrueFalse]\n"
                      "[test.cpp:3:22]: (style) Condition 'strlen(\"abc\")==1' is always false [knownConditionTrueFalse]\n"
                      "[test.cpp:4:23]: (style) Condition 'wcslen(L\"abc\")==3' is always true [knownConditionTrueFalse]\n"
                      "[test.cpp:5:23]: (style) Condition 'wcslen(L\"abc\")==1' is always false [knownConditionTrueFalse]\n",
                      errout_str());

        check("int foo(bool a, bool b) {\n"
              "  if(!a && b && (!a == !b))\n"
              "   return 1;\n"
              "  return 0;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:6] -> [test.cpp:2:21]: (style) Condition '!a==!b' is always false [knownConditionTrueFalse]\n", errout_str());

        // #10454
        check("struct S {\n"
              "    int f() const { return g() ? 0 : 1; }\n"
              "    bool g() const { return u == 18446744073709551615ULL; }\n"
              "    unsigned long long u{};\n"
              "};\n");
        ASSERT_EQUALS("", errout_str());

        // #8358
        check("void f(double d) { if ((d * 0) != 0) {} }\n");
        ASSERT_EQUALS("", errout_str());

        // #6870
        check("struct S {\n"
              "    int* p;\n"
              "    void f() const;\n"
              "    int g();\n"
              "};\n"
              "void S::f() {\n"
              "    if ((p == NULL) || ((p) && (g() >= *p))) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:7:12] -> [test.cpp:7:26]: (style) Condition 'p' is always true [knownConditionTrueFalse]\n", errout_str());

        // #10749
        check("struct Interface {\n"
              "    virtual int method() = 0;\n"
              "};\n"
              "struct Child : Interface {\n"
              "   int method() override { return 0; }\n"
              "   auto foo() {\n"
              "       if (method() == 0)\n"
              "           return true;\n"
              "       else\n"
              "           return false;\n"
              "   }\n"
              "};\n"
              "struct GrandChild : Child {\n"
              "   int method() override  { return 1; }\n"
              "};\n");
        ASSERT_EQUALS("", errout_str());

        // #6855
        check("struct S { int i; };\n"
              "void f(S& s) {\n"
              "    if (!(s.i > 0) && (s.i != 0))\n"
              "        s.i = 0;\n"
              "    else if (s.i < 0)\n"
              "        s.s = 0;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:15] -> [test.cpp:5:18]: (style) Condition 's.i<0' is always false [knownConditionTrueFalse]\n", errout_str());

        // #6857
        check("int bar(int i) { return i; }\n"
              "void foo() {\n"
              "    if (bar(1) == 0 && bar(1) > 0) {}\n"
              "}\n");
        // TODO handle function calls without side effects better
        // these warnings are shown if isConstExpression is removed from the checker
        TODO_ASSERT_EQUALS("[test.cpp:3:16]: (style) Condition 'bar(1)==0' is always false [knownConditionTrueFalse]\n"
                           "[test.cpp:3:31]: (style) Condition 'bar(1)>0' is always true [knownConditionTrueFalse]\n",
                           "",
                           errout_str());

        check("struct S { int bar(int i) const; };\n"
              "void foo(const S& s) {\n"
              "    if (s.bar(1) == 0 && s.bar(1) > 0) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:23]: (warning) Logical conjunction always evaluates to false: s.bar(1) == 0 && s.bar(1) > 0. [incorrectLogicOperator]\n",
                      errout_str());

        check("struct B {\n" // #10618
              "    void Modify();\n"
              "    static void Static();\n"
              "    virtual void CalledByModify();\n"
              "};\n"
              "struct D : B {\n"
              "    int i{};\n"
              "    void testV();\n"
              "    void testS();\n"
              "    void CalledByModify() override { i = 0; }\n"
              "};\n"
              "void D::testV() {\n"
              "    i = 1;\n"
              "    B::Modify();\n"
              "    if (i == 1) {}\n"
              "}\n"
              "void D::testS() {\n"
              "    i = 1;\n"
              "    B::Static();\n"
              "    if (i == 1) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:20:11]: (style) Condition 'i==1' is always true [knownConditionTrueFalse]\n", errout_str());

        check("typedef struct { bool x; } s_t;\n" // #8446
              "unsigned f(bool a, bool b) {\n"
              "    s_t s;\n"
              "    const unsigned col = a ? (s.x = false) : (b = true);\n"
              "    if (!s.x) {}\n"
              "    return col;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("struct S {\n" // #11233
              "    static std::string m;\n"
              "    static void f() { m = \"abc\"; }\n"
              "    static void g() {\n"
              "        m.clear();\n"
              "        f();\n"
              "        if (m.empty()) {}\n"
              "    }\n"
              "};\n");
        ASSERT_EQUALS("", errout_str());

        // #11203
        check("void f() {\n"
              "    int i = 10;\n"
              "    if(i > 9.9){}\n"
              "    float f = 9.9f;\n"
              "    if(f < 10) {}\n"
              "}\n");
        ASSERT_EQUALS(
            "[test.cpp:3:10]: (style) Condition 'i>9.9' is always true [knownConditionTrueFalse]\n"
            "[test.cpp:5:10]: (style) Condition 'f<10' is always true [knownConditionTrueFalse]\n",
            errout_str());
        check("constexpr int f() {\n" // #11238
              "    return 1;\n"
              "}\n"
              "constexpr bool g() {\n"
              "    return f() == 1;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("int g() { return -1; }\n"
              "void f() {\n"
              "    if (g() == 1 && g() == -1) {}\n"
              "}\n");
        // TODO handle function calls without side effects better
        // these warnings are shown if isConstExpression is removed from the checker
        TODO_ASSERT_EQUALS("[test.cpp:3:13]: (style) Condition 'g()==1' is always false [knownConditionTrueFalse]\n"
                           "[test.cpp:3:25]: (style) Condition 'g()==-1' is always true [knownConditionTrueFalse]\n",
                           "",
                           errout_str());

        // #9817
        check("void f(float x) {\n"
              "    if (x <= 0) {}\n"
              "    else if (x < 1) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #10426
        check("int f() {\n"
              "    std::string s;\n"
              "    for (; !s.empty();) {}\n"
              "    for (; s.empty();) {}\n"
              "    if (s.empty()) {}\n"
              "    if ((bool)0) {}\n"
              "    return s.empty();"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:12]: (style) Condition '!s.empty()' is always false [knownConditionTrueFalse]\n"
                      "[test.cpp:4:19]: (style) Condition 's.empty()' is always true [knownConditionTrueFalse]\n"
                      "[test.cpp:5:16]: (style) Condition 's.empty()' is always true [knownConditionTrueFalse]\n"
                      "[test.cpp:6:9]: (style) Condition '(bool)0' is always false [knownConditionTrueFalse]\n",
                      errout_str());

        check("int f(bool b) {\n"
              "    if (b) return static_cast<int>(1);\n"
              "    return (int)0;\n"
              "}\n"
              "bool g(bool b) {\n"
              "    if (b) return static_cast<int>(1);\n"
              "    return (int)0;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("int f() { return 3; }\n"
              "int g() { return f(); }\n"
              "int h() { if (f()) {} }\n"
              "int i() { return f() == 3; }\n");
        // TODO handle function calls without side effects better
        // if the isConstExpression is removed from the checker then this warning is shown
        TODO_ASSERT_EQUALS("[test.cpp:3:16]: (style) Condition 'f()' is always true [knownConditionTrueFalse]\n",
                           "",
                           errout_str());

        check("int f() {\n"
              "    const char *n;\n"
              "    return((n=42) &&\n"
              "           *n == 'A');\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(std::istringstream& i) {\n" // #9327
              "    std::string s;\n"
              "    if (!(i >> s))\n"
              "        return;\n"
              "    if (!(i >> s))\n"
              "        return;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #11227
        check("struct S {\n"
              "	int get();\n"
              "};\n"
              "void f(const S* s) {\n"
              "    if (!s)\n"
              "        return;\n"
              "    g(s ? s->get() : 0);\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:5:9] -> [test.cpp:7:7]: (style) Condition 's' is always true [knownConditionTrueFalse]\n", errout_str());

        check("void f(const char* o) {\n" // #11558
              "    if (!o || !o[0])\n"
              "        return;\n"
              "    if (o[0] == '-' && o[1]) {\n"
              "        if (o[1] == '-') {}\n"
              "        if (o[1] == '\\0') {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:4:25] -> [test.cpp:6:18]: (style) Condition 'o[1]=='\\0'' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void f(int x) {\n" // #11449
              "    int i = x;\n"
              "    i = (std::min)(i, 1);\n"
              "    if (i == 1) {}\n"
              "    int j = x;\n"
              "    j = (::std::min)(j, 1);\n"
              "    if (j == 1) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void h(int);\n" // #11679
              "bool g(int a) { h(a); return false; }\n"
              "bool f(int i) {\n"
              "    return g(i);\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(std::string a) {\n" // #11051
              "    a = \"x\";\n"
              "    if (a == \"x\") {}\n"
              "    return a;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:11]: (style) Condition 'a==\"x\"' is always true [knownConditionTrueFalse]\n", errout_str());

        check("void g(bool);\n"
              "void f() {\n"
              "    int i = 5;\n"
              "    int* p = &i;\n"
              "    g(i == 7);\n" // <- argument is always false but cannot be removed therefore warning should NOT be written
              "    g(p == nullptr);\n" // <- argument is always false but cannot be removed therefore warning should NOT be written
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("enum E { E0, E1 };\n"
              "void f() {\n"
              "	static_assert(static_cast<int>(E::E1) == 1);\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("struct a {\n"
              "  bool g();\n"
              "  int h();\n"
              "};\n"
              "void f(a c, int d, int e) {\n"
              "  if (c.g() && c.h()) {}\n"
              "  else {\n"
              "    bool u = false;\n"
              "    if (d && e)\n"
              "      u = true;\n"
              "    if (u) {}\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("int f(int i) {\n" // #11741
              "    i = -i - 1;\n"
              "    if (i < 0 || i >= 20)\n"
              "        return 0;\n"
              "    return 1;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("namespace S { int s{}; };\n" // #11046
              "void f(bool b) {\n"
              "    if (S::s) {\n"
              "        if (b) {\n"
              "            if (S::s) {}\n"
              "        }\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:10] -> [test.cpp:5:18]: (warning) Identical inner 'if' condition is always true. [identicalInnerCondition]\n", errout_str());

        check("void f() {\n" // #10811
              "    int i = 0;\n"
              "    if ((i = g(), 1) != 0) {}\n"
              "}\n");
        // the condition is always true but we can't remove the condition therefore no warning is expected
        ASSERT_EQUALS("", errout_str());

        check("void f(unsigned i) {\n"
              "    const int a[2] = {};\n"
              "    const int* q = a + i;\n"
              "    if (q) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:4:9]: (style) Condition 'q' is always true [knownConditionTrueFalse]\n", errout_str());

        check("void f() {\n" // #12786
              "    const int b[2] = {};\n"
              "    if (b) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:9]: (style) Condition 'b' is always true [knownConditionTrueFalse]\n", errout_str());

        check("void f(int i) {\n"
              "    int j = 0;\n"
              "    switch (i) {\n"
              "    case 1:\n"
              "        j = 0;\n"
              "        break;\n"
              "    default:\n"
              "        j = 1;\n"
              "    }\n"
              "    if (j != 0) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f() {\n"
              "    const char *s1 = foo();\n"
              "    const char *s2 = bar();\n"
              "    if (s2 == NULL)\n"
              "        return;\n"
              "    size_t len = s2 - s1;\n"
              "    if (len == 0)\n"
              "        return;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("int h();\n" // #12858
              "bool g() {\n"
              "    bool b{};\n"
              "    try {\n"
              "        int x = h();\n"
              "        switch (x) {\n"
              "        default:\n"
              "            b = true;\n"
              "        }\n"
              "    }\n"
              "    catch (...) {\n"
              "        b = false;\n"
              "    }\n"
              "    return b;\n"
              "}\n"
              "void f() {\n"
              "    if (g()) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("int f(int x, int y) {\n" // #11822
              "    if (x) {\n"
              "        switch (y) {\n"
              "        case 1:\n"
              "            return 7;\n"
              "        }\n"
              "    }\n"
              " \n"
              "    if (y)\n"
              "        return 8;\n"
              " \n"
              "    if (x)\n"
              "        return 9;\n"
              " \n"
              "    return 0;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("int g();\n" // #10561
              "bool h();\n"
              "int f() {\n"
              "    bool b = false;\n"
              "    try {\n"
              "        switch (g()) {\n"
              "        default:\n"
              "            b = h();\n"
              "        }\n"
              "    }\n"
              "    catch (...) {}\n"
              "    return b ? 1 : 0;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("struct S {\n"
              "    const S* get2() const {\n"
              "        if (mS)\n"
              "            return mS;\n"
              "        return this;\n"
              "    }\n"
              "    S* mS = nullptr;\n"
              "};\n"
              "void f2() {\n"
              "    const S s;\n"
              "    const S* sp2 = s.get2();\n"
              "    if (sp2) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:13] -> [test.cpp:12:9]: (style) Condition 'sp2' is always true [knownConditionTrueFalse]\n", errout_str());

        check("struct S {\n"
              "    void f(int i);\n"
              "    bool g() const { return !m.empty(); }\n"
              "    std::set<int> m;\n"
              "};\n"
              "void S::f(int i) {\n"
              "    bool b = g();\n"
              "    auto it = m.find(i);\n"
              "    if (it != m.end()) {\n"
              "        m.erase(it);\n"
              "        if (g() != b) {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("struct S {\n" // #14392
              "    bool g() const { return m; }\n"
              "    bool m{};\n"
              "};\n"
              "bool f(S s) {\n"
              "    if (s.g()) {\n"
              "        bool b = s.g();\n"
              "        return b;\n"
              "    }\n"
              "    return false;\n"
              "}\n");
        TODO_ASSERT_EQUALS("[test.cpp:6:12] -> [test.cpp:7:21]: (style) Assigned value 's.g()' is always true [knownConditionTrueFalse]\n", "", errout_str());

        check("static bool parse(int r) {\n" // #15031
              "    bool res = false;\n"
              "    return res;\n"
              "}\n"
              "\n"
              "int main (void) {\n"
              "    bool res = parse(1101);\n"
              "    return res;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(const void* p) {\n" // #11519
              "    bool b = false;\n"
              "    if (!p && !b) {}\n"
              "    if (!b) {}\n"
              "    (void)b;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:15]: (style) Condition '!b' is always true [knownConditionTrueFalse]\n"
                      "[test.cpp:4:9]: (style) Condition '!b' is always true [knownConditionTrueFalse]\n",
                      errout_str());

        check("struct C {\n" // #12532
              "    void f() const;\n"
              "    int a, b;\n"
              "};\n"
              "void C::f() const {\n"
              "    if (a)\n"
              "        return;\n"
              "    if (!b) {}\n"
              "    if (a) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:6:9] -> [test.cpp:9:9]: (warning) Identical condition 'a', second condition is always false [identicalConditionAfterEarlyExit]\n",
                      errout_str());

        check("bool b() { return false; }\n" // #10452
              "void f() {\n"
              "    if (b()) {}\n"
              "    if (!b()) {}\n"
              "}\n");
        // TODO handle function calls without side effects better
        // these warnings are shown if isConstExpression is removed from the checker
        TODO_ASSERT_EQUALS("[test.cpp:3:10]: (style) Condition 'b()' is always false [knownConditionTrueFalse]\n"
                           "[test.cpp:4:9]: (style) Condition '!b()' is always true [knownConditionTrueFalse]\n",
                           "",
                           errout_str());

        check("int g();\n" // a value modified inside a nested branch must be lowered to possible
              "void f(int outer, int inner) {\n"
              "    int bits = 0;\n"
              "    if (outer) {\n"
              "        if (inner == 1)\n"
              "            bits = g();\n"
              "    }\n"
              "    if (bits > 0) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("int g();\n" // the modifying branch has an escaping sibling - still must be lowered
              "void f(int t, int u) {\n"
              "    int v = 0;\n"
              "    if (t) {\n"
              "        if (u == 2)\n"
              "            v = g();\n"
              "        else\n"
              "            return;\n"
              "    }\n"
              "    if (v > 0) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("bool f(int x) {\n" // only the innermost else escapes - x is 0 or >1 afterwards, not known
              "    if (!x) {}\n"
              "    else if (x > 1) {}\n"
              "    else return false;\n"
              "    return x ? false : true;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("bool f(int x) {\n" // the branch's fall-through path must clear the escape
              "    if (x) { if (x > 1) {} else return false; }\n"
              "    return x ? false : true;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f() {\n"
              "    if (42) {}\n"
              "    if (42U) {}\n"
              "    if (42L) {}\n"
              "    if (42UL) {}\n"
              "    if (42LL) {}\n"
              "    if (042) {}\n"
              "    if (0x42) {}\n"
              "    if (0b101010) {}\n"
              "    if (!42) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:9]: (style) Condition '42' is always true [knownConditionTrueFalse]\n"
                      "[test.cpp:3:9]: (style) Condition '42U' is always true [knownConditionTrueFalse]\n"
                      "[test.cpp:4:9]: (style) Condition '42L' is always true [knownConditionTrueFalse]\n"
                      "[test.cpp:5:9]: (style) Condition '42UL' is always true [knownConditionTrueFalse]\n"
                      "[test.cpp:6:9]: (style) Condition '42LL' is always true [knownConditionTrueFalse]\n"
                      "[test.cpp:7:9]: (style) Condition '042' is always true [knownConditionTrueFalse]\n"
                      "[test.cpp:8:9]: (style) Condition '0x42' is always true [knownConditionTrueFalse]\n"
                      "[test.cpp:9:9]: (style) Condition '0b101010' is always true [knownConditionTrueFalse]\n"
                      "[test.cpp:10:9]: (style) Condition '!42' is always false [knownConditionTrueFalse]\n",
                      errout_str());

        check("bool g(int = 1) __attribute__((pure));\n"
              "void f() {\n"
              "    int n = 0;\n"
              "    if (g(), n) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:4:12]: (style) Condition 'g(),n' is always false [knownConditionTrueFalse]\n",
                      errout_str());
    }

    void alwaysTrueSymbolic()
    {
        check("void f(const uint32_t x) {\n"
              "    uint32_t y[1];\n"
              "    y[0]=x;\n"
              "    if(x > 0 || y[0] < 42){}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:4:10] -> [test.cpp:4:22]: (style) Condition 'y[0]<42' is always true [knownConditionTrueFalse]\n", errout_str());

        check("void f(int x, int y) {\n"
              "    if(x < y && x < 42) {\n"
              "        --x;\n"
              "        if(x == y) {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:10] -> [test.cpp:4:14]: (style) Condition 'x==y' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void f(bool a, bool b) {  if (a == b && a && !b){} }\n");
        ASSERT_EQUALS("[test.cpp:1:41] -> [test.cpp:1:46]: (style) Condition '!b' is always false [knownConditionTrueFalse]\n", errout_str());

        check("bool f(bool a, bool b) { if(a && b && (!a)){} }\n");
        ASSERT_EQUALS("[test.cpp:1:29] -> [test.cpp:1:40]: (style) Condition '!a' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void f(int x, int y) {\n"
              "  if (x < y) {\n"
              "    auto z = y - x;\n"
              "    if (z < 1) {}\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:9] -> [test.cpp:4:11]: (style) Condition 'z<1' is always false [knownConditionTrueFalse]\n", errout_str());

        check("bool f(int &index, const int s, const double * const array, double & x) {\n"
              "    if (index >= s)\n"
              "        return false;\n"
              "    else {\n"
              "        x = array[index];\n"
              "        return (index++) >= s;\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("struct a {\n"
              "  a *b() const;\n"
              "} c;\n"
              "void d() {\n"
              "  a *e = nullptr;\n"
              "  e = c.b();\n"
              "  if (e) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("int g(int i) {\n"
              "  if (i < 256)\n"
              "    return 1;\n"
              "  const int N = 2 * i;\n"
              "  i -= 256;\n"
              "  if (i == 0)\n"
              "    return 0;\n"
              "  return N;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int i, int j) {\n"
              "    if (i < j) {\n"
              "        i++;\n"
              "        if (i >= j)\n"
              "            return;\n"
              "        i++;\n"
              "        if (i >= j) {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("int get_delta() {\n"
              "    clock_t now_ms = (clock() / (CLOCKS_PER_SEC / 1000));\n"
              "    static clock_t last_clock_ms = now_ms;\n"
              "    clock_t delta = now_ms - last_clock_ms;\n"
              "    last_clock_ms = now_ms;\n"
              "    if (delta > 50)\n"
              "        delta = 50;\n"
              "    return delta;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #10555
        check("struct C {\n"
              "  int GetI() const { return i; }\n"
              "  int i{};\n"
              "};\n"
              "struct B {\n"
              "    C *m_PC{};\n"
              "    Modify();\n"
              "};\n"
              "struct D : B {\n"
              "  void test();  \n"
              "};\n"
              "void D::test() {\n"
              "    const int I = m_PC->GetI();\n"
              "    Modify();\n"
              "    if (m_PC->GetI() != I) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #10624
        check("struct Data {\n"
              "  Base* PBase{};\n"
              "};\n"
              "void f(Data* BaseData) {\n"
              "  Base* PObj = BaseData->PBase;\n"
              "  if (PObj == nullptr)\n"
              "    return;\n"
              "  Derived* pD = dynamic_cast<Derived*>(PObj);\n"
              "  if (pD) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #9549
        check("void f(const uint32_t v) {\n"
              "    const uint32_t v16 = v >> 16;\n"
              "    if (v16) {\n"
              "        const uint32_t v8 = v16 >> 8;\n"
              "        if (v8) {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #10649
        check("void foo(struct diag_msg *msg) {\n"
              "    msg = msg->next;\n"
              "    if (msg == NULL)\n"
              "        return CMD_OK;\n"
              "    msg = msg->next;\n"
              "    if (msg == NULL)\n"
              "        return CMD_OK;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("int foo(bool a, bool b) {\n"
              "  if((!a == !b) && !a && b)\n"
              "   return 1;\n"
              "  return 0;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:20] -> [test.cpp:2:26]: (style) Condition 'b' is always false [knownConditionTrueFalse]\n", errout_str());

        // #11124
        check("struct Basket {\n"
              "	std::vector<int> getApples() const;\n"
              "	std::vector<int> getBananas() const;	\n"
              "};\n"
              "int getFruit(const Basket & b, bool preferApples)\n"
              "{\n"
              "    std::vector<int> apples = b.getApples();\n"
              "    int apple = apples.empty() ? -1 : apples.front();\n"
              "    std::vector<int> bananas = b.getBananas();\n"
              "    int banana = bananas.empty() ? -1 : bananas.front();\n"
              "    int fruit = std::max(apple, banana);\n"
              "    if (fruit == -1)\n"
              "        return fruit;\n"
              "    if (std::min(apple, banana) != -1)\n"
              "        fruit = preferApples ? apple : banana;\n"
              "    return fruit;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(const std::string & s, int i) {\n"
              "    const char c = s[i];\n"
              "    if (!std::isalnum(c)) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("struct S {\n" // #11404
              "    int f() const;\n"
              "    void g();\n"
              "};\n"
              "void h(std::vector<S*>::iterator it) {\n"
              "    auto i = (*it)->f();\n"
              "    (*it)->g();\n"
              "    auto j = (*it)->f();\n"
              "    if (i == j) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #11384
        check("bool f(const int* it, const int* end) {\n"
              "	return (it != end) && *it++ &&\n"
              "           (it != end) && *it;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #12116
        check("void f(int n) {\n"
              "    for (int i = 0; i < N; ++i) {\n"
              "        if (i < n) {}\n"
              "        else if (i > n) {}\n"
              "        else {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #12681
        check("void f(unsigned u) {\n"
              "      if (u > 0) {\n"
              "             u--;\n"
              "             if (u == 0) {}\n"
              "      }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(unsigned u) {\n"
              "      if (u < 0xFFFFFFFF) {\n"
              "             u++;\n"
              "             if (u == 0xFFFFFFFF) {}\n"
              "      }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(bool a, bool b) {\n" // #12937
              "    bool c = !a && b;\n"
              "    if (a) {}\n"
              "    else {\n"
              "        if (c) {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(unsigned x) {\n" // #13522
              "    unsigned u = x;\n"
              "    int i = u - 0;\n"
              "    if (i < 0) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("struct A { int x; int y; };\n"
              "void use(int);\n"
              "void test(A a) {\n"
              "    int i = a.x;\n"
              "    int j = a.x;\n"
              "    use(j);\n"
              "    if (i == j) {}\n"
              "    if (i == a.x) {}\n"
              "    if (j == a.x) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:7:11]: (style) Condition 'i==j' is always true [knownConditionTrueFalse]\n"
                      "[test.cpp:8:11]: (style) Condition 'i==a.x' is always true [knownConditionTrueFalse]\n"
                      "[test.cpp:9:11]: (style) Condition 'j==a.x' is always true [knownConditionTrueFalse]\n",
                      errout_str());

        check("struct S { int i; };\n" // #12795
              "struct T {\n"
              "    std::map<std::string, S*> m;\n"
              "    S* get(const std::string& s) { return m[s]; }\n"
              "    void modify() { for (const auto& e : m) e.second->i = 0; }\n"
              "};\n"
              "void f(T& t) {\n"
              "    const S* p = t.get(\"abc\");\n"
              "    const int o = p->i;\n"
              "    t.modify();\n"
              "    if (p->i == o) {}\n"
              "}\n");
        TODO_ASSERT_EQUALS("",
                           "[test.cpp:11:14]: (style) Condition 'p->i==o' is always true [knownConditionTrueFalse]\n",
                           errout_str());

        check("void f(int x) {\n" // #12320
              "    int a = 0, b = 0, c = 0;\n"
              "    a = x;\n"
              "    if (a) b = x;\n"
              "    if (b) c = x;\n"
              "    if (c) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int a, int b) {\n" // #11437
              "    a = a < b ? b : a;\n"
              "    if (a != b) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
    }

    void alwaysTrueInfer() {
        check("void f(int x) {\n"
              "    if (x > 5) {\n"
              "        x++;\n"
              "        if (x == 1) {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:11] -> [test.cpp:4:15]: (style) Condition 'x==1' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void f(int x) {\n"
              "    if (x > 5) {\n"
              "        x++;\n"
              "        if (x != 1) {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:11] -> [test.cpp:4:15]: (style) Condition 'x!=1' is always true [knownConditionTrueFalse]\n", errout_str());

        // #6890
        check("void f(int i) {\n"
              "    int x = i;\n"
              "    if (x >= 1) {}\n"
              "    else {\n"
              "        x = 8 - x;\n"
              "        if (x == -1) {}\n"
              "        else {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:11] -> [test.cpp:6:15]: (style) Condition 'x==-1' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void f(int i) {\n"
              "    int x = i;\n"
              "    if (x >= 1) {}\n"
              "    else {\n"
              "        x = 8 - x;\n"
              "        if (x != -1) {}\n"
              "        else {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:11] -> [test.cpp:6:15]: (style) Condition 'x!=-1' is always true [knownConditionTrueFalse]\n", errout_str());

        check("void f(int i) {\n"
              "    int x = i;\n"
              "    if (x >= 1) {}\n"
              "    else {\n"
              "        x = 8 - x;\n"
              "        if (x >= -1) {}\n"
              "        else {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:11] -> [test.cpp:6:15]: (style) Condition 'x>=-1' is always true [knownConditionTrueFalse]\n", errout_str());

        check("void f(int i) {\n"
              "    int x = i;\n"
              "    if (x >= 1) {}\n"
              "    else {\n"
              "        x = 8 - x;\n"
              "        if (x > -1) {}\n"
              "        else {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:11] -> [test.cpp:6:15]: (style) Condition 'x>-1' is always true [knownConditionTrueFalse]\n", errout_str());

        check("void f(int i) {\n"
              "    int x = i;\n"
              "    if (x >= 1) {}\n"
              "    else {\n"
              "        x = 8 - x;\n"
              "        if (x < -1) {}\n"
              "        else {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:11] -> [test.cpp:6:15]: (style) Condition 'x<-1' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void f(int i) {\n"
              "    int x = i;\n"
              "    if (x >= 1) {}\n"
              "    else {\n"
              "        x = 8 - x;\n"
              "        if (x <= -1) {}\n"
              "        else {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:11] -> [test.cpp:6:15]: (style) Condition 'x<=-1' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void f(int i) {\n"
              "    int x = i;\n"
              "    if (x >= 1) {}\n"
              "    else {\n"
              "        x = 8 - x;\n"
              "        if (x > 7) {}\n"
              "        else {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:11] -> [test.cpp:6:15]: (style) Condition 'x>7' is always true [knownConditionTrueFalse]\n", errout_str());

        check("void f(int i) {\n"
              "    int x = i;\n"
              "    if (x >= 1) {}\n"
              "    else {\n"
              "        x = 8 - x;\n"
              "        if (x > 9) {}\n"
              "        else {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int i) {\n"
              "    int x = i;\n"
              "    if (x >= 1) {}\n"
              "    else {\n"
              "        x = 8 - x;\n"
              "        if (x > 10) {}\n"
              "        else {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #11100
        check("struct T {\n"
              "  bool m{};\n"
              "  void f(bool b);\n"
              "  bool get() const { return m; }\n"
              "  void set(bool v) { m = v; }\n"
              "};\n"
              "void T::f(bool b) {\n"
              "	bool tmp = get();\n"
              "	set(b);\n"
              "	if (tmp != get()) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #9541
        check("int f(int pos, int a) {\n"
              "    if (pos <= 0)\n"
              "        pos = 0;\n"
              "    else if (pos < a)\n"
              "        if(pos > 0)\n"
              "            --pos;\n"
              "    return pos;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:13] -> [test.cpp:5:16]: (style) Condition 'pos>0' is always true [knownConditionTrueFalse]\n", errout_str());

        // #9721
        check("void f(int x) {\n"
              "    if (x > 127) {\n"
              "        if ( (x>255) || (-128>x) )\n"
              "            return;\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:11] -> [test.cpp:3:30]: (style) Condition '-128>x' is always false [knownConditionTrueFalse]\n", errout_str());

        // #8778
        check("void f() {\n"
              "    for(int i = 0; i < 19; ++i)\n"
              "        if(i<=18) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:13]: (style) Condition 'i<=18' is always true [knownConditionTrueFalse]\n", errout_str());

        // #8209
        check("void f() {\n"
              "    for(int x = 0; x < 3; ++x)\n"
              "        if(x == -5) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:14]: (style) Condition 'x==-5' is always false [knownConditionTrueFalse]\n", errout_str());

        // #8407
        check("int f(void) {\n"
              "    for(int i = 0; i <1; ++i)\n"
              "        if(i == 0) return 1; \n" // <<
              "        else return 0;\n"
              "    return -1;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:14]: (style) Condition 'i==0' is always true [knownConditionTrueFalse]\n", errout_str());

        check("void f(unsigned int u1, unsigned int u2) {\n"
              "    if (u1 <= 10 && u2 >= 20) {\n"
              "        if (u1 != u2) {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:12] -> [test.cpp:3:16]: (style) Condition 'u1!=u2' is always true [knownConditionTrueFalse]\n", errout_str());

        // #10544
        check("void f(int N) {\n"
              "    if (N > 0) {\n"
              "        while (N)\n"
              "            N = test();\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #11098
        check("void f(unsigned int x) { if (x == -1u) {} }\n");
        ASSERT_EQUALS("", errout_str());

        check("bool f(const int *p, const int *q) {\n"
              "    return p != NULL && q != NULL && p == NULL;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:14] -> [test.cpp:2:40]: (style) Condition 'p==NULL' is always false [knownConditionTrueFalse]\n", errout_str());

        check("struct S {\n" // #11789
              "    std::vector<int> v;\n"
              "    void f(int i) const;\n"
              "};\n"
              "void S::f(int i) const {\n"
              "    int j = i - v.size();\n"
              "    if (j >= 0) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int i) {\n" // #12039
              "    if ((128 + i < 255 ? 128 + i : 255) > 0) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("struct S {\n" // #12727
              "    bool f() const {\n"
              "        return g() > 0;\n"
              "    }\n"
              "    std::size_t g() const {\n"
              "        return 5 - h();\n"
              "    }\n"
              "    std::size_t h() const {\n"
              "        if (x > 7)\n"
              "            return 5;\n"
              "        return (5 + x) % 5;\n"
              "    }\n"
              "    std::size_t x;\n"
              "};\n");
        ASSERT_EQUALS("", errout_str());

        check("int g();\n" // #13441
              "void f() {\n"
              "    int (*p)() = g;\n"
              "    if (p == nullptr) {}\n"
              "    if (g == nullptr) {}\n"
              "    auto q = g;\n"
              "    if (q == nullptr) {}\n"
              "};\n");
        TODO_ASSERT_EQUALS("[test.cpp:4:11]: (style) Condition 'p==nullptr' is always false [knownConditionTrueFalse]\n"
                           "[test.cpp:5:11]: (style) Condition 'g==nullptr' is always false [knownConditionTrueFalse]\n"
                           "[test.cpp:7:11]: (style) Condition 'q==nullptr' is always false [knownConditionTrueFalse]\n",
                           "[test.cpp:4:11]: (style) Condition 'p==nullptr' is always false [knownConditionTrueFalse]\n"
                           "[test.cpp:5:11]: (style) Condition 'g==nullptr' is always false [knownConditionTrueFalse]\n",
                           errout_str());
    }

    void alwaysTrueContainer() {
        // #9329
        check("void c1(std::vector<double>&);\n"
              "void c2(std::vector<double>&);\n"
              "void foo(int flag) {\n"
              "    std::vector<double> g;\n"
              "    if (flag)\n"
              "        c1(g );\n"
              "    else\n"
              "        c2(g );\n"
              "    if ( !g.empty() )\n"
              "        return;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void foo(int flag) {\n"
              "    std::vector<double> g;\n"
              "    if (flag)\n"
              "        c1(g );\n"
              "    else\n"
              "        c2(g );\n"
              "    if ( !g.empty() )\n"
              "        return;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("struct A {\n"
              "    std::vector<int> v;\n"
              "    void g();\n"
              "    void f(bool b) {\n"
              "        v.clear();\n"
              "        g();\n"
              "        return !v.empty();\n"
              "    }\n"
              "};\n");
        ASSERT_EQUALS("", errout_str());

        // #10409
        check("void foo(const std::string& s) {\n"
              "    if( s.size() < 2 ) return;\n"
              "    if( s == \"ab\" ) return;\n"
              "    if( s.size() < 3 ) return;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void foo(const std::string& s) {\n"
              "    if( s.size() < 2 ) return;\n"
              "    if( s != \"ab\" )\n"
              "        if( s.size() < 3 ) return;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #10226
        check("int f(std::vector<int>::iterator it, const std::vector<int>& vector) {\n"
              "    if (!(it != vector.end() && it != vector.begin()))\n"
              "        throw 0;\n"
              "    if (it != vector.end() && *it == 0)\n"
              "        return -1;\n"
              "    return *it;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:14] -> [test.cpp:4:12]: (style) Condition 'it!=vector.end()' is always true [knownConditionTrueFalse]\n", errout_str());

        // #11303
        check("void f(int n) {\n"
              "    std::vector<char> buffer(n);\n"
              "    if(buffer.back() == 0 ||\n"
              "       buffer.back() == '\\n' ||\n"
              "       buffer.back() == '\\0') {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:22] -> [test.cpp:5:22]: (style) Condition 'buffer.back()=='\\0'' is always false [knownConditionTrueFalse]\n", errout_str());

        // #9353
        check("struct X { std::string s; };\n"
              "void f(const std::vector<X>&v) {\n"
              "    for (std::vector<X>::const_iterator it = v.begin(); it != v.end(); ++it)\n"
              "        if (!it->s.empty()) {\n"
              "            if (!it->s.empty()) {}\n"
              "        }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:4:13] -> [test.cpp:5:17]: (style) Condition '!it->s.empty()' is always true [knownConditionTrueFalse]\n", errout_str());

        check("struct X { std::string s; };\n"
              "void f(const std::vector<struct X>&v) {\n"
              "    for (std::vector<struct X>::const_iterator it = v.begin(); it != v.end(); ++it)\n"
              "        if (!it->s.empty()) {\n"
              "            if (!it->s.empty()) {}\n"
              "        }\n"
              "}\n");
        TODO_ASSERT_EQUALS("[test.cpp:4:13] -> [test.cpp:5:17]: (style) Condition '!it->s.empty()' is always true [knownConditionTrueFalse]\n", "", errout_str());

        // #10508
        check("bool f(const std::string& a, const std::string& b) {\n"
              "    return a.empty() || (b.empty() && a.empty());\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:19] -> [test.cpp:2:46]: (style) Condition 'a.empty()' is always false [knownConditionTrueFalse]\n", errout_str());

        check("struct A {\n"
              "    struct iterator;\n"
              "    iterator begin() const;\n"
              "    iterator end() const;\n"
              "};\n"
              "A g();\n"
              "void f(bool b) {\n"
              "    std::set<int> s;\n"
              "    auto v = g();\n"
              "    s.insert(v.begin(), v.end());\n"
              "    if(!b && s.size() != 1)\n"
              "        return;\n"
              "    if(!s.empty()) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("int f(std::string s) {\n"
              "    if (s.empty())\n"
              "        return -1;\n"
              "    s += '\\n';\n"
              "    if (s.empty())\n"
              "        return -1;\n"
              "    return -1;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:5:16]: (style) Condition 's.empty()' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void f(std::string& p) {\n"
              "    const std::string d{ \"abc\" };\n"
              "    p += d;\n"
              "    if(p.empty()) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:4:15]: (style) Condition 'p.empty()' is always false [knownConditionTrueFalse]\n", errout_str());

        check("bool f(int i, FILE* fp) {\n"
              "  std::string s = \"abc\";\n"
              "  s += std::to_string(i);\n"
              "  s += \"\\n\";\n"
              "  return fwrite(s.c_str(), 1, s.length(), fp) == s.length();\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(const std::string& s) {\n" // #9148
              "    if (s.empty() || s.size() < 1) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:16] -> [test.cpp:2:31]: (style) Condition 's.size()<1' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void bar(std::vector<int>& vv) {\n" // #11464
              "    class F {\n"
              "    public:\n"
              "        F(int, std::vector<int>& lv) : mV(lv) {\n"
              "            mV.push_back(0);\n"
              "        }\n"
              "    private:\n"
              "        std::vector<int>& mV;\n"
              "    } fi(1, vv);\n"
              "}\n"
              "void g() {\n"
              "    std::vector<int> v;\n"
              "    bar(v);\n"
              "    if (v.empty()) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("struct F {\n"
              "    F(int, std::vector<int>&lv) : mV(lv) {\n"
              "        mV.push_back(0);\n"
              "    }\n"
              "    std::vector<int>& mV;\n"
              "};\n"
              "void g(std::vector<int>& vv) {\n"
              "    F(1, vv);\n"
              "}\n"
              "void f() {\n"
              "    std::vector<int> v;\n"
              "    g(v);\n"
              "    if (v.empty()) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
    }

    void alwaysTrueLoop()
    {
        check("long foo() {\n"
              "  bool bUpdated = false;\n"
              "  long Ret{};\n"
              "  do {\n"
              "    Ret = bar();\n"
              "    if (Ret == 0) {\n"
              "      if (bUpdated)\n"
              "        return 1;\n"
              "      bUpdated = true;\n"
              "    }\n"
              "    else\n"
              "      bUpdated = false;\n"
              "  }\n"
              "  while (bUpdated);\n"
              "  return Ret;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("bool foo() {\n"
              "  bool bFirst = true;\n"
              "  do {\n"
              "    if (bFirst)\n"
              "      bar();\n"
              "    if (baz())\n"
              "      break;       \n"
              "    bFirst = false;\n"
              "  } while (true);\n"
              "  return bFirst;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f() {\n"
              "   void * pool = NULL;\n"
              "   do {\n"
              "      pool = malloc(40);\n"
              "      if (dostuff())\n"
              "         break;\n"
              "      pool = NULL;\n"
              "   }\n"
              "   while (0);\n"
              "   if (pool) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #8499
        check("void f(void)\n"
              "{\n"
              "    for (int i = 0; i < 2; ++i)\n"
              "    {\n"
              "        for (int j = 0; j < 8; ++j)\n"
              "        {\n"
              "            if ( (i==0|| i==1)\n" // << always true
              "              && (j==0) )\n"
              "            {;}\n"
              "        }\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:7:20] -> [test.cpp:7:27]: (style) Condition 'i==1' is always true [knownConditionTrueFalse]\n", errout_str());

        // #10863
        check("void f(const int A[], int Len) {\n"
              "  if (Len <= 0)\n"
              "    return;\n"
              "  int I = 0;\n"
              "  while (I < Len) {\n"
              "    int K = I + 1;\n"
              "    for (; K < Len; K++) {\n"
              "      if (A[I] != A[K])\n"
              "        break;\n"
              "    } \n"
              "    I = K;   \n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f() {\n" // #11434
              "    const int N = 5;\n"
              "    bool a[N];\n"
              "    for (int i = 0; i < N; a[i++] = false);\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f() {\n" // #8192
              "    for (int i = 0; i > 10; ++i) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:23]: (style) Condition 'i>10' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void f() {\n"
              "    for (int i = 1000; i < 20; ++i) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:26]: (style) Condition 'i<20' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void f(int n) {\n" // the loop runs but its simulation does not change the state
              "    if (n > 0) {\n"
              "        int i, j;\n"
              "        for (i = j = 0; i < n; i = j) {\n"
              "            while (j < n)\n"
              "                j++;\n"
              "        }\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("int foo(int foo, int bar, bool baz, bool flag) {\n"
              "    if (baz && flag) {\n"
              "        do {\n"
              "            if (bar==42)\n"
              "                return 0;\n"
              "        } while (flag);\n"
              "    }\n"
              "    return foo;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:16] -> [test.cpp:6:18]: (style) Condition 'flag' is always true [knownConditionTrueFalse]\n", errout_str());
    }

    void alwaysTrueTryCatch()
    {
        check("void g();\n"
              "void f(int x)\n"
              "{\n"
              "    if( x ) {\n"
              "        try {\n"
              "            g();\n"
              "        }\n"
              "        catch(...) {\n"
              "            return;\n"
              "        }\n"
              "    }\n"
              "    g();\n"
              "    if( x ) {\n"
              "        g();\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void g();\n"
              "void h();\n"
              "void f(int x) {\n"
              "    if( x ) {\n"
              "        try {\n"
              "            g();\n"
              "            return;\n"
              "        }\n"
              "        catch( ... ) {}\n"
              "    }\n"
              "    h();\n"
              "    if( x ) {\n"
              "        g();\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f() {\n" // #10701
              "    std::string s;\n"
              "    try {\n"
              "        try {\n"
              "            s = g();\n"
              "        }\n"
              "        catch (const Err& err) {}\n"
              "    }\n"
              "    catch (const std::exception& e) {}\n"
              "    if (s != \"abc\") {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
    }

    void alwaysTrueSideEffect() {
        check("bool check(const char* const);\n" // #14416
              "void create(const char*);\n"
              "void f(const char* n) {\n"
              "    if (!check(n)) {\n"
              "        create(n);\n"
              "        if (check(n)) {}\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
    }

    void alwaysTruePremiumMisra() {
        const char code[] = "void f() {\n"
                            "  if (3 > 2) {}\n"
                            "}\n";

        check(code);
        ASSERT_EQUALS("", errout_str());

        Settings misraSettings;
        misraSettings.premiumArgs = "--misra-c-2012";
        check(code, misraSettings);
        ASSERT_EQUALS("[test.cpp:2:9]: (style) Condition '3>2' is always true [knownConditionTrueFalse]\n", errout_str());
    }

    void multiConditionAlwaysTrue() {
        check("void f() {\n"
              "  int val = 0;\n"
              "  if (val < 0) continue;\n"
              "  if (val > 0) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f() {\n"
              "  int val = 0;\n"
              "  if (val < 0) {\n"
              "    if (val > 0) {}\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f() {\n"
              "  int val = 0;\n"
              "  if (val < 0) {\n"
              "    if (val < 0) {}\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f() {\n"
              "  int activate = 0;\n"
              "  int foo = 0;\n"
              "  if (activate) {}\n"
              "  else if (foo) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:4:7]: (style) Condition 'activate' is always false [knownConditionTrueFalse]\n"
                      "[test.cpp:5:12]: (style) Condition 'foo' is always false [knownConditionTrueFalse]\n", errout_str());

        // #6904
        check("void f() {\n"
              "  const int b[2] = { 1,0 };\n"
              "  if(b[1] == 2) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:11]: (style) Condition 'b[1]==2' is always false [knownConditionTrueFalse]\n", errout_str());

        // #9878
        check("void f(bool a, bool b) {\n"
              "    if (a && b){;}\n"
              "    else if (!a && b){;}\n"
              "    else if (!a && !b){;}\n"
              "    else {;}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
    }

    void duplicateCondition() {
        check("void f(bool x) {\n"
              "    if(x) {}\n"
              "    if(x) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:8] -> [test.cpp:3:8]: (style) The if condition is the same as the previous if condition [duplicateCondition]\n",
                      errout_str());

        check("void f(int x) {\n"
              "    if(x == 1) {}\n"
              "    if(x == 1) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:10] -> [test.cpp:3:10]: (style) The if condition is the same as the previous if condition [duplicateCondition]\n",
                      errout_str());

        check("void f(int x) {\n"
              "    if(x == 1) {}\n"
              "    if(x == 2) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int x) {\n"
              "    if(x == 1) {}\n"
              "    if(x != 1) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(bool x) {\n"
              "    if(x) {}\n"
              "    g();\n"
              "    if(x) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int x) {\n"
              "    if(x == 1) { x++; }\n"
              "    if(x == 1) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #8996
        check("void g(int** v);\n"
              "void f() {\n"
              "  int a = 0;\n"
              "  int b = 0;\n"
              "  int* d[] = {&a, &b};\n"
              "  g(d);\n"
              "  if (a) {}\n"
              "  if (b) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #9311
        check("struct c {\n"
              "  int* p;\n"
              "};\n"
              "void g(struct c* v);\n"
              "void f() {\n"
              "  int a = 0;\n"
              "  int b = 0;\n"
              "  struct c d[] = {{&a}, {&b}};\n"
              "  g(d);\n"
              "  if (a) {}\n"
              "  if (b) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #8993
        check("void f(const std::string& x) {\n"
              "  auto y = x;\n"
              "  if (x.empty()) y = \"1\";\n"
              "  if (y.empty()) return;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // #9106
        check("struct A {int b;};\n"
              "void f(A a, int c) {\n"
              "    if (a.b) a.b = c;\n"
              "    if (a.b) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("struct A {\n"
              "    int a;\n"
              "    void b() const {\n"
              "        return a == 1;\n"
              "    }\n"
              "    void c();\n"
              "    void d() {\n"
              "        if(b()) {\n"
              "            c();\n"
              "        }\n"
              "        if (b()) {\n"
              "            a = 3;\n"
              "        }\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("struct A {\n"
              "    int a;\n"
              "    void b() const {\n"
              "        return a == 1;\n"
              "    }\n"
              "    void d() {\n"
              "        if(b()) {\n"
              "            a = 2;\n"
              "        }\n"
              "        if (b()) {\n"
              "            a = 3;\n"
              "        }\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("struct A {\n"
              "    int a;\n"
              "    void b() const {\n"
              "        return a == 1;\n"
              "    }\n"
              "    void d() {\n"
              "        if(b()) {\n"
              "        }\n"
              "        if (b()) {\n"
              "            a = 3;\n"
              "        }\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:7:13] -> [test.cpp:9:14]: (style) The if condition is the same as the previous if condition [duplicateCondition]\n",
                      errout_str());

        check("void f(bool a, bool b) {\n"
              "    auto g = [&] { b = !a; };\n"
              "    if (b)\n"
              "        g();\n"
              "    if (b) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void g(bool& a);\n"
              "void f(bool b) {\n"
              "    auto h = std::bind(&g, std::ref(b));\n"
              "    if (b)\n"
              "        h();\n"
              "    if (b) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int *i) {\n"
              "  if (*i == 0) {\n"
              "    *i = 1;\n"
              "  }\n"
              "  if (*i == 0) {\n"
              "  }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void g(std::function<void()>);\n"
              "void f(std::vector<int> v) {\n"
              "    auto x = [&v] { v.push_back(1); };\n"
              "    if(v.empty()) {\n"
              "        g(x);\n"
              "    }\n"
              "    if(v.empty())\n"
              "        return;\n"
              "    return;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("struct S { int i; };\n"
              "int f(const S& s) {\n"
              "    int a = 0, b = 0;\n"
              "    if (s.i == 0)\n"
              "        a = 1;\n"
              "    if (s.i == 0)\n"
              "        b = 1;\n"
              "    return a + b;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:4:13] -> [test.cpp:6:13]: (style) The if condition is the same as the previous if condition [duplicateCondition]\n", errout_str());

        check("void f(double d) {\n" // #12712
              "    if (std::isfinite(d)) {}\n"
              "    if (std::isfinite(d)) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:22] -> [test.cpp:3:22]: (style) The if condition is the same as the previous if condition [duplicateCondition]\n", errout_str());

        check("struct S { int x; };\n" // #12391
              "int f(const struct S* a, const struct S* b) {\n"
              "    const struct S* p = b;\n"
              "    if (a->x < p->x) p++;\n"
              "    if (a->x < p->x) p++;\n"
              "    return p->x;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // do not crash
        check("void assign(const MMA& other) {\n"
              "    if (mPA.cols != other.mPA.cols || mPA.rows != other.mPA.rows)\n"
              "        ;\n"
              "    if (other.mPA.cols > 0 && other.mPA.rows > 0)\n"
              "        ;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void foo() {\n" // #11202
              "    float f = 0x1.4p+3;\n"
              "    if (f > 10.0) {}\n"
              "    if (f < 10.0) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(char* s, const char* p) {\n" // #14070
              "    strcpy(s, p);\n"
              "}\n"
              "void g() {\n"
              "    char s1[10] = \"\";\n"
              "    char s2[10] = \"\";\n"
              "    f(s1, \"123\");\n"
              "    f(s2, \"1234\");\n"
              "    if (strlen(s1) > 0) {}\n"
              "    if (strlen(s2) > 0) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void g(int*);\n" // #14428
              "int f(int* const p) {\n"
              "    int i = 0;\n"
              "    if (*p == 0)\n"
              "        g(p);\n"
              "    if (*p == 0)\n"
              "        i = 1;\n"
              "    return i;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void g(const int*);\n"
              "int f(const int* const p) {\n"
              "    int i = 0;\n"
              "    if (*p == 0)\n"
              "        g(p);\n"
              "    if (*p == 0)\n"
              "        i = 1;\n"
              "    return i;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:4:12] -> [test.cpp:6:12]: (style) The if condition is the same as the previous if condition [duplicateCondition]\n", errout_str());
    }

    void checkInvalidTestForOverflow() {
        check("void f(char *p, unsigned int x) {\n"
              "    assert((p + x) < p);\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:20]: (warning) Invalid test for overflow '(p+x)<p'; pointer overflow is undefined behavior. Some mainstream compilers remove such overflow tests when optimising the code and assume it's always false. [invalidTestForOverflow]\n", errout_str());

        check("void f(char *p, unsigned int x) {\n"
              "    assert((p + x) >= p);\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:20]: (warning) Invalid test for overflow '(p+x)>=p'; pointer overflow is undefined behavior. Some mainstream compilers remove such overflow tests when optimising the code and assume it's always true. [invalidTestForOverflow]\n", errout_str());

        check("void f(char *p, unsigned int x) {\n"
              "    assert(p > (p + x));\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:14]: (warning) Invalid test for overflow 'p>(p+x)'; pointer overflow is undefined behavior. Some mainstream compilers remove such overflow tests when optimising the code and assume it's always false. [invalidTestForOverflow]\n", errout_str());

        check("void f(char *p, unsigned int x) {\n"
              "    assert(p <= (p + x));\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:14]: (warning) Invalid test for overflow 'p<=(p+x)'; pointer overflow is undefined behavior. Some mainstream compilers remove such overflow tests when optimising the code and assume it's always true. [invalidTestForOverflow]\n", errout_str());

        check("void f(signed int x) {\n" // unsigned overflow => don't warn
              "    assert(x + 100U < x);\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());


        // x + c < x

#define MSG(EXPR, RESULT)   "[test.cpp:1:30]: (warning) Invalid test for overflow '" EXPR "'; signed integer overflow is undefined behavior. Some mainstream compilers remove such overflow tests when optimising the code and assume it's always " RESULT ". [invalidTestForOverflow]\n"

        check("int f(int x) { return x + 10 > x; }\n");
        ASSERT_EQUALS(MSG("x+10>x", "true"), errout_str());

        check("int f(int x) { return x + 10 >= x; }\n");
        ASSERT_EQUALS(MSG("x+10>=x", "true"), errout_str());

        check("int f(int x) { return x + 10 < x; }\n");
        ASSERT_EQUALS(MSG("x+10<x", "false"), errout_str());

        check("int f(int x) { return x + 10 <= x; }\n");
        ASSERT_EQUALS(MSG("x+10<=x", "false"), errout_str());

        check("int f(int x) { return x - 10 > x; }\n");
        ASSERT_EQUALS(MSG("x-10>x", "false"), errout_str());

        check("int f(int x) { return x - 10 >= x; }\n");
        ASSERT_EQUALS(MSG("x-10>=x", "false"), errout_str());

        check("int f(int x) { return x - 10 < x; }\n");
        ASSERT_EQUALS(MSG("x-10<x", "true"), errout_str());

        check("int f(int x) { return x - 10 <= x; }\n");
        ASSERT_EQUALS(MSG("x-10<=x", "true"), errout_str());

        // x + y < x
#undef MSG
#define MSG(EXPR, RESULT)   "[test.cpp:1:36]: (warning) Invalid test for overflow '" EXPR "'; signed integer overflow is undefined behavior. Some mainstream compilers removes handling of overflows when optimising the code and change the code to '" RESULT "'. [invalidTestForOverflow]\n"

        check("int f(int x, int y) { return x + y < x; }\n");
        ASSERT_EQUALS(MSG("x+y<x", "y<0"), errout_str());

        check("int f(int x, int y) { return x + y <= x; }\n");
        ASSERT_EQUALS(MSG("x+y<=x", "y<=0"), errout_str());

        check("int f(int x, int y) { return x + y > x; }\n");
        ASSERT_EQUALS(MSG("x+y>x", "y>0"), errout_str());

        check("int f(int x, int y) { return x + y >= x; }\n");
        ASSERT_EQUALS(MSG("x+y>=x", "y>=0"), errout_str());

        // x - y < x
        check("int f(int x, int y) { return x - y < x; }\n");
        ASSERT_EQUALS(MSG("x-y<x", "y>0"), errout_str());

        check("int f(int x, int y) { return x - y <= x; }\n");
        ASSERT_EQUALS(MSG("x-y<=x", "y>=0"), errout_str());

        check("int f(int x, int y) { return x - y > x; }\n");
        ASSERT_EQUALS(MSG("x-y>x", "y<0"), errout_str());

        check("int f(int x, int y) { return x - y >= x; }\n");
        ASSERT_EQUALS(MSG("x-y>=x", "y<=0"), errout_str());
    }

    void checkConditionIsAlwaysTrueOrFalseInsideIfWhile() {
        check("void f() {\n"
              "    enum states {A,B,C};\n"
              "    const unsigned g_flags = B|C;\n"
              "    if(g_flags & A) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:4:16]: (style) Condition 'g_flags&A' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void f() {\n"
              "    int a = 5;"
              "    if(a) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:22]: (style) Condition 'a' is always true [knownConditionTrueFalse]\n", errout_str());

        check("void f() {\n"
              "    int a = 5;"
              "    while(a + 1) { a--; }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f() {\n"
              "    int a = 5;"
              "    while(a + 1) { return; }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:27]: (style) Condition 'a+1' is always true [knownConditionTrueFalse]\n", errout_str());
    }

    void alwaysTrueFalseInLogicalOperators() {
        check("bool f();\n"
              "void foo() { bool x = true; if(x||f()) {}}\n");
        ASSERT_EQUALS("[test.cpp:2:32]: (style) Condition 'x' is always true [knownConditionTrueFalse]\n", errout_str());

        check("void foo(bool b) { bool x = true; if(x||b) {}}\n");
        ASSERT_EQUALS("[test.cpp:1:38]: (style) Condition 'x' is always true [knownConditionTrueFalse]\n", errout_str());

        check("void foo(bool b) { if(true||b) {}}\n");
        ASSERT_EQUALS("", errout_str());

        check("bool f();\n"
              "void foo() { bool x = false; if(x||f()) {}}\n");
        ASSERT_EQUALS("[test.cpp:2:33]: (style) Condition 'x' is always false [knownConditionTrueFalse]\n", errout_str());

        check("bool f();\n"
              "void foo() { bool x = false; if(x&&f()) {}}\n");
        ASSERT_EQUALS("[test.cpp:2:33]: (style) Condition 'x' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void foo(bool b) { bool x = false; if(x&&b) {}}\n");
        ASSERT_EQUALS("[test.cpp:1:39]: (style) Condition 'x' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void foo(bool b) { if(false&&b) {}}\n");
        ASSERT_EQUALS("", errout_str());

        check("bool f();\n"
              "void foo() { bool x = true; if(x&&f()) {}}\n");
        ASSERT_EQUALS("[test.cpp:2:32]: (style) Condition 'x' is always true [knownConditionTrueFalse]\n", errout_str());

        // #9578
        check("bool f(const std::string &s) {\n"
              "        return s.size()>2U && s[0]=='4' && s[0]=='2';\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:35] -> [test.cpp:2:48]: (style) Condition 's[0]=='2'' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void f(int i) { if (i == 1 || 2) {} }\n"); // #12487
        ASSERT_EQUALS("[test.cpp:1:28]: (style) Condition 'i==1||2' is always true [knownConditionTrueFalse]\n", errout_str());

        check("enum E { E1 = 1, E2 = 2 };\n"
              "void f(int i) { if (i == E1 || E2) {} }\n");
        ASSERT_EQUALS("[test.cpp:2:29]: (style) Condition 'i==E1||E2' is always true [knownConditionTrueFalse]\n", errout_str());

        check("void f(bool a, bool b) {\n" // #11614
              "    if (b) {\n"
              "        bool x = !b || a;\n"
              "    }\n"
              "}\n"
              "void g(bool a, bool b) {\n"
              "    if (!b) {\n"
              "        bool x = a || b;\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:9] -> [test.cpp:3:18]: (style) Condition '!b' is always false [knownConditionTrueFalse]\n"
                      "[test.cpp:7:9] -> [test.cpp:8:23]: (style) Condition 'b' is always false [knownConditionTrueFalse]\n",
                      errout_str());
    }

    void pointerAdditionResultNotNull() {
        check("void f(char *ptr) {\n"
              "  if (ptr + 1 != 0);\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:15]: (warning) Comparison is wrong. Result of 'ptr+1' can't be 0 unless there is pointer overflow, and pointer overflow is undefined behaviour. [pointerAdditionResultNotNull]\n", errout_str());
    }

    void duplicateConditionalAssign() {
        setMultiline();

        check("void f(int& x, int y) {\n"
              "    if (x == y)\n"
              "        x = y;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:11]: style: Assignment 'x=y' is redundant with condition 'x==y'. [duplicateConditionalAssign]\n"
                      "[test.cpp:2:11]: note: Condition 'x==y'\n"
                      "[test.cpp:3:11]: note: Assignment 'x=y' is redundant\n", errout_str());

        check("void f(int& x, int y) {\n"
              "    if (x != y)\n"
              "        x = y;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:11]: style: The statement 'if (x!=y) x=y' is logically equivalent to 'x=y'. [duplicateConditionalAssign]\n"
                      "[test.cpp:3:11]: note: Assignment 'x=y'\n"
                      "[test.cpp:2:11]: note: Condition 'x!=y' is redundant\n", errout_str());

        check("void f(int& x, int y) {\n"
              "    if (x == y)\n"
              "        x = y;\n"
              "    else\n"
              "        x = 1;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:11]: style: Assignment 'x=y' is redundant with condition 'x==y'. [duplicateConditionalAssign]\n"
                      "[test.cpp:2:11]: note: Condition 'x==y'\n"
                      "[test.cpp:3:11]: note: Assignment 'x=y' is redundant\n", errout_str());

        check("void f(int& x, int y) {\n"
              "    if (x != y)\n"
              "        x = y;\n"
              "    else\n"
              "        x = 1;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int& x, int y) {\n"
              "    if (x == y)\n"
              "        x = y + 1;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void g();\n"
              "void f(int& x, int y) {\n"
              "    if (x == y) {\n"
              "        x = y;\n"
              "        g();\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("bool f(bool b) {\n"
              "    if (b)\n"
              "        b = false;\n"
              "    else\n"
              "        g();\n"
              "    return b;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void f(int& i) {\n"
              "    if (!i)\n"
              "        i = 1; \n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("struct S {\n" // #9406
              "    S() : b(false) {}\n"
              "    void f() {\n"
              "        if (b) b = true;\n"
              "        if (b) b = false;\n"
              "        if (!b) b = true;\n"
              "        if (!b) b = false;\n"
              "    }\n"
              "    bool b;\n"
              "};\n");
        ASSERT_EQUALS("[test.cpp:4:13]: style: The statement 'if (b) b=true' is redundant. [duplicateConditionalAssign]\n"
                      "[test.cpp:4:18]: note: Assignment 'b=true'\n"
                      "[test.cpp:4:13]: note: Condition 'b' is redundant\n"
                      "[test.cpp:5:13]: style: The statement 'if (b) b=false' is logically equivalent to 'b=false'. [duplicateConditionalAssign]\n"
                      "[test.cpp:5:18]: note: Assignment 'b=false'\n"
                      "[test.cpp:5:13]: note: Condition 'b' is redundant\n"
                      "[test.cpp:6:13]: style: The statement 'if (!b) b=true' is logically equivalent to 'b=true'. [duplicateConditionalAssign]\n"
                      "[test.cpp:6:19]: note: Assignment 'b=true'\n"
                      "[test.cpp:6:13]: note: Condition '!b' is redundant\n"
                      "[test.cpp:7:13]: style: The statement 'if (!b) b=false' is redundant. [duplicateConditionalAssign]\n"
                      "[test.cpp:7:19]: note: Assignment 'b=false'\n"
                      "[test.cpp:7:13]: note: Condition '!b' is redundant\n",
                      errout_str());

        check("void f(bool& b) {\n" // #14915
              "    if (b == true)\n"
              "        b = false;\n"
              "}\n"
              "void g(bool& b) {\n"
              "    if (b == false)\n"
              "        b = false;\n"
              "}\n"
              "void h(bool& b) {\n"
              "    if (b != true)\n"
              "        b = false;\n"
              "}\n"
              "void i(bool& b) {\n"
              "    if (b != false)\n"
              "        b = false;\n"
              "}\n"
              "void j(bool& b) {\n"
              "    if (b == true)\n"
              "        b = true;\n"
              "}\n"
              "void k(bool& b) {\n"
              "    if (true == b)\n"
              "        b = false;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:11]: style: The statement 'if (b==true) b=false' is logically equivalent to 'b=false'. [duplicateConditionalAssign]\n"
                      "[test.cpp:3:11]: note: Assignment 'b=false'\n"
                      "[test.cpp:2:11]: note: Condition 'b==true' is redundant\n"
                      "[test.cpp:6:11]: style: The statement 'if (b==false) b=false' is redundant. [duplicateConditionalAssign]\n"
                      "[test.cpp:7:11]: note: Assignment 'b=false'\n"
                      "[test.cpp:6:11]: note: Condition 'b==false' is redundant\n"
                      "[test.cpp:10:11]: style: The statement 'if (b!=true) b=false' is redundant. [duplicateConditionalAssign]\n"
                      "[test.cpp:11:11]: note: Assignment 'b=false'\n"
                      "[test.cpp:10:11]: note: Condition 'b!=true' is redundant\n"
                      "[test.cpp:14:11]: style: The statement 'if (b!=false) b=false' is logically equivalent to 'b=false'. [duplicateConditionalAssign]\n"
                      "[test.cpp:15:11]: note: Assignment 'b=false'\n"
                      "[test.cpp:14:11]: note: Condition 'b!=false' is redundant\n"
                      "[test.cpp:18:11]: style: The statement 'if (b==true) b=true' is redundant. [duplicateConditionalAssign]\n"
                      "[test.cpp:19:11]: note: Assignment 'b=true'\n"
                      "[test.cpp:18:11]: note: Condition 'b==true' is redundant\n"
                      "[test.cpp:22:14]: style: The statement 'if (true==b) b=false' is logically equivalent to 'b=false'. [duplicateConditionalAssign]\n"
                      "[test.cpp:23:11]: note: Assignment 'b=false'\n"
                      "[test.cpp:22:14]: note: Condition 'true==b' is redundant\n",
                      errout_str());
    }

    void checkAssignmentInCondition() {
        check("void f(std::string s) {\n"
              "    if (s=\"123\"){}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:10]: (style) Suspicious assignment in condition. Condition 's=\"123\"' is always true. [assignmentInCondition]\n", errout_str());

        check("void f(std::string *p) {\n"
              "    if (p=foo()){}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        // the assignments are always false/true.. but "assignment in condition" would be a different checker
        // knownConditionTrueFalse should only warn if code can be removed.
        check("void f(uint32_t u) {\n" // #2490
              "    if ((u = 0x00000000) || (u = 0xffffffff)) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
    }

    void compareOutOfTypeRange() {
        const Settings settingsUnix64 = settingsBuilder().severity(Severity::style).platform(Platform::Type::Unix64).build();
        const Settings settingsUnix32 = settingsBuilder().severity(Severity::style).platform(Platform::Type::Unix32).build();
        const Settings settingsWin64 = settingsBuilder().severity(Severity::style).platform(Platform::Type::Win64).build();
        const char plainCharComparisons[] = "void f(char c) {\n"
                                            "  if (c == 300) {}\n"
                                            "  if (c > 300) {}\n"
                                            "  if (c < -200) {}\n"
                                            "  if (c == 128) {}\n"
                                            "  if (c < -1) {}\n"
                                            "  if (c > 300u) {}\n"
                                            "  if (c == 300u) {}\n"
                                            "  if (300 < c) {}\n"
                                            "}\n";
        const std::string plainCharDiagnostics = "[test.cpp:2:12]: (style) Comparing expression of type 'char' against value 300. Condition is always false. [compareValueOutOfTypeRangeError]\n"
                                                 "[test.cpp:3:11]: (style) Comparing expression of type 'char' against value 300. Condition is always false. [compareValueOutOfTypeRangeError]\n"
                                                 "[test.cpp:4:12]: (style) Comparing expression of type 'char' against value -200. Condition is always false. [compareValueOutOfTypeRangeError]\n"
                                                 "[test.cpp:5:12]: (style) Comparing expression of type 'char' against value 128. Condition is always false. [compareValueOutOfTypeRangeError]\n"
                                                 "[test.cpp:8:12]: (style) Comparing expression of type 'char' against value 300. Condition is always false. [compareValueOutOfTypeRangeError]\n"
                                                 "[test.cpp:9:7]: (style) Comparing expression of type 'char' against value 300. Condition is always false. [compareValueOutOfTypeRangeError]\n";
        const Settings* const platforms[] = {&settingsUnix64, &settingsUnix32, &settingsWin64};
        for (const Settings* platform : platforms) {
            check(plainCharComparisons, *platform);
            ASSERT_EQUALS(plainCharDiagnostics, errout_str());
        }

        const char danmarPlainCharComparisons[] = "void f(char c, const char* s) {\n"
                                                  "  if (c == 0xFF) {}\n"
                                                  "  if (c == 200) {}\n"
                                                  "  if (*s == 0xEF) {}\n"
                                                  "  if (c > 127) {}\n"
                                                  "  if (c == 128) {}\n"
                                                  "}\n";
        const std::string danmarPlainCharDiagnostics =
            "[test.cpp:2:12]: (style) Comparing expression of type 'char' against value 255. Condition is always false. [compareValueOutOfTypeRangeError]\n"
            "[test.cpp:3:12]: (style) Comparing expression of type 'char' against value 200. Condition is always false. [compareValueOutOfTypeRangeError]\n"
            "[test.cpp:4:13]: (style) Comparing expression of type 'const char' against value 239. Condition is always false. [compareValueOutOfTypeRangeError]\n"
            "[test.cpp:5:11]: (style) Comparing expression of type 'char' against value 127. Condition is always false. [compareValueOutOfTypeRangeError]\n"
            "[test.cpp:6:12]: (style) Comparing expression of type 'char' against value 128. Condition is always false. [compareValueOutOfTypeRangeError]\n";
        const Settings* const signedCharPlatforms[] = {&settingsUnix64, &settingsWin64};
        for (const Settings* platform : signedCharPlatforms) {
            check(danmarPlainCharComparisons, *platform);
            ASSERT_EQUALS(danmarPlainCharDiagnostics, errout_str());
        }

        Settings settingsUnsignedChar = settingsBuilder().severity(Severity::style).platform(Platform::Type::Unix64).build();
        settingsUnsignedChar.platform.defaultSign = 'u';
        check("void f(char c) {\n"
              "  if (c == 200) {}\n"
              "  if (c == 300) {}\n"
              "  if (c < 0) {}\n"
              "}\n", settingsUnsignedChar);
        ASSERT_EQUALS("[test.cpp:3:12]: (style) Comparing expression of type 'char' against value 300. Condition is always false. [compareValueOutOfTypeRangeError]\n"
                      "[test.cpp:4:11]: (style) Comparing expression of type 'char' against value 0. Condition is always false. [compareValueOutOfTypeRangeError]\n",
                      errout_str());

        check("void f(char ch2) {\n"
              "    if (ch2 == static_cast<char>(0xbb)) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());

        // wchar_t is unsigned 16-bit on Windows
        check("void f(wchar_t w, const wchar_t* s, long long x) {\n"
              "  if (w == 0xFFFF) {}\n"
              "  if (w > 32767) {}\n"
              "  if (*s == 0xFEFF) {}\n"
              "  if ((wchar_t)x > 40000) {}\n"
              "  int y = 0xFFFF;\n"
              "  if ((wchar_t)y == 0xFFFF) {}\n"
              "  if (w > 65535) {}\n"
              "}\n", settingsWin64);
        ASSERT_EQUALS("[test.cpp:8:11]: (style) Comparing expression of type 'unsigned wchar_t' against value 65535. Condition is always false. [compareValueOutOfTypeRangeError]\n"
                      "[test.cpp:7:18]: (style) Condition '(wchar_t)y==0xFFFF' is always true [knownConditionTrueFalse]\n",
                      errout_str());

        check("void f(unsigned char c) {\n"
              "  if (c == 256) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:2:12]: (style) Comparing expression of type 'unsigned char' against value 256. Condition is always false. [compareValueOutOfTypeRangeError]\n", errout_str());

        check("void f(unsigned char* b, int i) {\n" // #6372
              "  if (b[i] == 256) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:2:15]: (style) Comparing expression of type 'unsigned char' against value 256. Condition is always false. [compareValueOutOfTypeRangeError]\n", errout_str());

        check("void f(unsigned char c) {\n"
              "  if (c == 255) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());

        check("void f(bool b) {\n"
              "  if (b == true) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());

        // #10372
        check("void f(signed char x) {\n"
              "  if (x == 0xff) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:2:12]: (style) Comparing expression of type 'signed char' against value 255. Condition is always false. [compareValueOutOfTypeRangeError]\n", errout_str());

        check("void f(short x) {\n"
              "  if (x == 0xffff) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:2:12]: (style) Comparing expression of type 'signed short' against value 65535. Condition is always false. [compareValueOutOfTypeRangeError]\n", errout_str());

        check("void f(int x) {\n"
              "  if (x == 0xffffffff) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());

        check("void f(long x) {\n"
              "  if (x == ~0L) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());

        check("void f(long long x) {\n"
              "  if (x == ~0LL) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());

        check("int f(int x) {\n"
              "    const int i = 0xFFFFFFFF;\n"
              "    if (x == i) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());

        check("void f() {\n"
              "  char c;\n"
              "  if ((c = foo()) != -1) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());

        check("void f(int x) {\n"
              "  if (x < 3000000000) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:2:11]: (style) Comparing expression of type 'signed int' against value 3000000000. Condition is always true. [compareValueOutOfTypeRangeError]\n", errout_str());

        check("void f(const signed char i) {\n" // #8545
              "    if (i >  -129) {}\n" // warn
              "    if (i >= -128) {}\n" // warn
              "    if (i >= -127) {}\n"
              "    if (i <  +128) {}\n" // warn
              "    if (i <= +127) {}\n" // warn
              "    if (i <= +126) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:2:15]: (style) Comparing expression of type 'const signed char' against value -129. Condition is always true. [compareValueOutOfTypeRangeError]\n"
                      "[test.cpp:3:15]: (style) Comparing expression of type 'const signed char' against value -128. Condition is always true. [compareValueOutOfTypeRangeError]\n"
                      "[test.cpp:5:15]: (style) Comparing expression of type 'const signed char' against value 128. Condition is always true. [compareValueOutOfTypeRangeError]\n"
                      "[test.cpp:6:15]: (style) Comparing expression of type 'const signed char' against value 127. Condition is always true. [compareValueOutOfTypeRangeError]\n",
                      errout_str());

        check("void f(const unsigned char u) {\n"
              "    if (u >  0) {}\n"
              "    if (u <  0) {}\n"
              "    if (u >= 0) {}\n"
              "    if (u <= 0) {}\n"
              "    if (u >  255) {}\n" // warn
              "    if (u <  255) {}\n"
              "    if (u >= 255) {}\n"
              "    if (u <= 255) {}\n" // warn
              "    if (0   <  u) {}\n"
              "    if (0   >  u) {}\n"
              "    if (0   <= u) {}\n"
              "    if (0   >= u) {}\n"
              "    if (255 <  u) {}\n" // warn
              "    if (255 >  u) {}\n"
              "    if (255 <= u) {}\n"
              "    if (255 >= u) {}\n" // warn
              "}\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:6:14]: (style) Comparing expression of type 'const unsigned char' against value 255. Condition is always false. [compareValueOutOfTypeRangeError]\n"
                      "[test.cpp:9:14]: (style) Comparing expression of type 'const unsigned char' against value 255. Condition is always true. [compareValueOutOfTypeRangeError]\n"
                      "[test.cpp:14:9]: (style) Comparing expression of type 'const unsigned char' against value 255. Condition is always false. [compareValueOutOfTypeRangeError]\n"
                      "[test.cpp:17:9]: (style) Comparing expression of type 'const unsigned char' against value 255. Condition is always true. [compareValueOutOfTypeRangeError]\n",
                      errout_str());

        check("void f(bool b) {\n" // #14037
              "    if (b != 2) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:2:14]: (style) Comparing expression of type 'bool' against value 2. Condition is always true. [compareValueOutOfTypeRangeError]\n",
                      errout_str());

        const Settings settingsUnspecified = settingsBuilder().severity(Severity::style).platform(Platform::Type::Unspecified).build();
        check("void f(unsigned int u, short s) {\n"
              "    if (u > 4294967295u) {}\n"
              "    if (s == 65536) {}\n"
              "}\n", settingsUnspecified);
        ASSERT_EQUALS("", errout_str());

        check("void f(unsigned int u, short s) {\n"
              "    if (u > 4294967295u) {}\n"
              "    if (s == 65536) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:2:13]: (style) Comparing expression of type 'unsigned int' against value 4294967295. Condition is always false. [compareValueOutOfTypeRangeError]\n"
                      "[test.cpp:3:14]: (style) Comparing expression of type 'signed short' against value 65536. Condition is always false. [compareValueOutOfTypeRangeError]\n",
                      errout_str());

        check("void f(short s) {\n"
              "    if (s == 0xFFFFFFFFu) {}\n"
              "    if (s == 0xFFFF8000u) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());
        check("enum Flags { F_NONE = 0, F_HIGH = 0x80000000 };\n"
              "void a(Flags f) { if (f == F_HIGH) {} }\n"
              "enum G { G1 = 0xFFFFFFFFu };\n"
              "void b(G g) { if (g == G1) {} }\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());
        check("enum Flags { F_NONE = 0, F_HIGH = 0x80000000 };\n"
              "void a(enum Flags f) { if (f == F_HIGH) {} }\n"
              "enum G { G1 = 0xFFFFFFFFu };\n"
              "void b(enum G g) { if (g == G1) {} }\n", settingsUnix64, false);
        ASSERT_EQUALS("", errout_str());
        check("enum Values { E_HIGH = 200 };\n"
              "void f(signed char c) { if (c == E_HIGH) {} }\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:2:34]: (style) Comparing expression of type 'signed char' against value 200. Condition is always false. [compareValueOutOfTypeRangeError]\n",
                      errout_str());

        // 'x >= 0' impossible leaves only negative x, whose images in the unsigned type are the top
        // half of its range. This covers the cast, the assignment and the mixed comparison.
        check("void use(int);\n"
              "void s7e(int x) { if (x >= 0) return; if ((unsigned)x == 0u) use(7); }\n"
              "void s7f(int x) { if (x >= 0) return; unsigned u = x; if (u == 0u) use(7); }\n"
              "void s7g(int x) { if (x >= 0) return; if (x == 0u) use(7); }\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:2:25] -> [test.cpp:2:55]: (style) Condition '(unsigned int)x==0u' is always false [knownConditionTrueFalse]\n"
                      "[test.cpp:3:25] -> [test.cpp:3:61]: (style) Condition 'u==0u' is always false [knownConditionTrueFalse]\n"
                      "[test.cpp:4:25] -> [test.cpp:4:45]: (style) Condition 'x==0u' is always false [knownConditionTrueFalse]\n",
                      errout_str());

        // The compatible type of an enum with a value that does not fit in int is unsigned, so a
        // variable of that enum must not be read as the truncated signed value.
        check("enum E { A = 0, B = 0xFFFFFFFF };\n"
              "void m() { E e = B; if (e > 2147483647) {} }\n"
              "enum Flags { F_NONE = 0, F_HIGH = 0x80000000 };\n"
              "void c() { Flags f = F_HIGH; if (f > 0) {} }\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:2:27]: (style) Condition 'e>2147483647' is always true [knownConditionTrueFalse]\n"
                      "[test.cpp:4:36]: (style) Condition 'f>0' is always true [knownConditionTrueFalse]\n",
                      errout_str());
        check("enum E { A = 0, B = 0xFFFFFFFF };\n"
              "void m(E e) { if (e > 0xFFFFFFFFu) {} }\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:2:23]: (style) Comparing expression of type 'unsigned int' against value 4294967295. Condition is always false. [compareValueOutOfTypeRangeError]\n",
                      errout_str());

        check("struct Unknown;\n"
              "void one_bound(Unknown* p) {\n"
              "    if (p->type >= 0) {\n"
              "        if ((int)p->type < 0) {}\n"
              "    }\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());

        check("struct Unknown;\n"
              "void alternative_paths(Unknown* p, bool choose) {\n"
              "    if (choose) {\n"
              "        if (p->type < 0) return;\n"
              "    } else {\n"
              "        if (p->type >= 20) return;\n"
              "    }\n"
              "    if ((int)p->type == 20) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());

        check("struct Unknown;\n"
              "void excluded_point(Unknown* p) {\n"
              "    if (p->type != 1) {\n"
              "        if ((int)p->type == 1) {}\n"
              "    }\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:3:17] -> [test.cpp:4:26]: (style) Condition '(int)p->type==1' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void f(const std::uint32_t& u) {\n" // #9078
              "    if (u >= UINT32_MAX) {}\n"
              "    if (u <= UINT32_MAX) {}\n"
              "    if (u > UINT32_MAX) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:14]: (style) Comparing expression of type 'const unsigned int &' against value 4294967295. Condition is always true. [compareValueOutOfTypeRangeError]\n"
                      "[test.cpp:4:13]: (style) Comparing expression of type 'const unsigned int &' against value 4294967295. Condition is always false. [compareValueOutOfTypeRangeError]\n",
                      errout_str());

        // no false positive when unsigned arithmetic wraps around
        check("void f(int x) {\n"
              "  if ((unsigned int)x - 1u == 0xFFFFFFFFu) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());

        check("void f(int x) {\n"
              "  if ((unsigned short)x - 1u == 0xFFFFFFFFu) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());

        // ~ is decreasing: cast range bounds must be mirrored, not kept
        check("void use(int);\n"
              "void f(int x) { if (~(unsigned int)x == 0xFFFFFFFFu) use(2); }\n"
              "void g(int x) { unsigned int m = ~(unsigned int)x; if (m == 0xFFFFFFFFu) use(1); }\n"
              "void h(int x) { if (~(unsigned char)x == -256) use(1); }\n"
              "void k(long long x) { if (~(int)x == 2147483647) use(7); }\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());

        // no false positive when narrow signed types wrap on in-place increment/decrement
        check("void use(int);\n"
              "void d1(int x) { signed char i = (signed char)x; i++; if (i == -128) use(1); }\n"
              "void d2(int x) { short i = (short)x; i++; if (i == -32768) use(2); }\n"
              "void d3(int x) { short i = (short)x; i += 1; if (i == -32768) use(3); }\n"
              "void d4(int x) { short i = (short)x; i--; if (i == 32767) use(4); }\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());

        check("void f(int x) {\n"
              "  if (~(unsigned char)x == -257) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:2:25]: (style) Condition '~(unsigned char)x==-257' is always false [knownConditionTrueFalse]\n", errout_str());

        // Signed result type after integer promotion must still warn
        check("void f(int x) {\n"
              "  if ((unsigned short)x + 1 == 0) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:2:29]: (style) Condition '(unsigned short)x+1==0' is always false [knownConditionTrueFalse]\n",
                      errout_str());

        // Direct cast bounds are preserved
        check("void f(int x) {\n"
              "  if ((unsigned int)x > 4294967295ULL) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:2:25]: (style) Comparing expression of type 'unsigned int' against value 4294967295. Condition is always false. [compareValueOutOfTypeRangeError]\n",
                      errout_str());

        // Reproduce the original typedef-heavy Simulink-generated pattern from #15000.
        check("void f(unsigned int x) {\n"
              "    unsigned long long tmp = ((unsigned long long)x) + 1ULL;\n"
              "    if (tmp > 4294967295ULL)\n"
              "        tmp = 4294967295ULL;\n"
              "    if ((((long long)((unsigned int)tmp)) - 1LL) < 0LL) {}\n"
              "    if ((((long long)((unsigned int)tmp)) - 1LL) > 4294967295LL) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:6:50]: (style) Condition '(((long long)((unsigned int)tmp))-1LL)>4294967295LL' is always false [knownConditionTrueFalse]\n",
                      errout_str());
        check("void f(unsigned int x) {\n"
              "    unsigned long long tmp = ((unsigned long long)x) + 1ULL;\n"
              "    if (tmp > 4294967295ULL)\n"
              "        tmp = 4294967295ULL;\n"
              "    if ((((long long)((unsigned int)tmp)) - 1LL) < 0LL) {}\n"
              "    if ((((long long)((unsigned int)tmp)) - 1LL) > 4294967295LL) {}\n"
              "}\n", settingsUnix64, false);
        ASSERT_EQUALS("[test.c:6:50]: (style) Condition '(((long long)((unsigned int)tmp))-1LL)>4294967295LL' is always false [knownConditionTrueFalse]\n",
                      errout_str());

        check("void f(unsigned long long tmp) {\n"
              "    if (tmp > 4294967295ULL)\n"
              "        tmp = 4294967295ULL;\n"
              "    if (static_cast<long long>(static_cast<unsigned int>(tmp)) - 1LL > 4294967295LL) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:4:70]: (style) Condition 'static_cast<long long>(static_cast<unsigned int>(tmp))-1LL>4294967295LL' is always false [knownConditionTrueFalse]\n",
                      errout_str());

        // cast directly around variable: both the range-based and the declared-type
        // analysis can prove the condition invariant; diag() must prevent duplicates
        check("void f(unsigned char c) {\n"
              "    if ((unsigned char)c > 255) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:2:28]: (style) Comparing expression of type 'unsigned char' against value 255. Condition is always false. [compareValueOutOfTypeRangeError]\n",
                      errout_str());

        check("void f(unsigned char c) {\n"
              "    if ((unsigned char)c == 256) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:2:29]: (style) Comparing expression of type 'unsigned char' against value 256. Condition is always false. [compareValueOutOfTypeRangeError]\n",
                      errout_str());

        check("void f(unsigned int u) {\n"
              "    if ((unsigned int)u > 4294967295ULL) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:2:27]: (style) Comparing expression of type 'unsigned int' against value 4294967295. Condition is always false. [compareValueOutOfTypeRangeError]\n",
                      errout_str());

        check("void f(unsigned short s) {\n"
              "    if ((unsigned int)s > 4294967295ULL) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:2:27]: (style) Comparing expression of type 'unsigned int' against value 4294967295. Condition is always false. [compareValueOutOfTypeRangeError]\n",
                      errout_str());

        // wchar_t range is derived through ValueType::getSizeOf()
        check("void f(wchar_t c) {\n"
              "    if ((wchar_t)c > 0x7fffffff) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:2:20]: (style) Condition '(wchar_t)c>0x7fffffff' is always false [knownConditionTrueFalse]\n",
                      errout_str());

        check("void f(unsigned int x) {\n"
              "    if (-(signed char)x < -129) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:2:25]: (style) Condition '-(char)x<-129' is always false [knownConditionTrueFalse]\n",
                      errout_str());

        check("void f(int x) {\n"
              "    if ((x) > 0) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());

        check("void f(unsigned int x) {\n"
              "    if ((unsigned int)x > 0) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());

        check("void f() {\n"
              "    long long ll = 1024 * 1024 * 1024;\n"
              "    if (ll * 8 < INT_MAX) {}\n"
              "    if (INT_MAX > ll * 8) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("bool f(int a, int b) {\n" // #12896
              "    if (a < INT_MIN && b > INT_MAX)\n"
              "        return true;\n"
              "    return false;\n"
              "}\n"
              "bool g(int x) {\n" // #6796
              "    return (x > INT_MAX) ? true : false;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:13]: (style) Comparing expression of type 'signed int' against value -2147483648. Condition is always false. [compareValueOutOfTypeRangeError]\n"
                      "[test.cpp:2:28]: (style) Comparing expression of type 'signed int' against value 2147483647. Condition is always false. [compareValueOutOfTypeRangeError]\n"
                      "[test.cpp:7:17]: (style) Comparing expression of type 'signed int' against value 2147483647. Condition is always false. [compareValueOutOfTypeRangeError]\n",
                      errout_str());

        check("void f(char c) {\n" // #11592
              "    if (c == 128) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:2:14]: (style) Comparing expression of type 'char' against value 128. Condition is always false. [compareValueOutOfTypeRangeError]\n",
                      errout_str());

        // #15000: bounds that only prove a range together must survive a narrowing conversion, whichever
        // order value flow creates them.
        const char narrowAfterClamp[] =
            "typedef signed char int8_t;\n"
            "typedef unsigned char uint8_t;\n"
            "void f(int x) {\n"
            "    if (x < 0 || x > 100) return;\n"
            "    if ((uint8_t)x > 200) {}\n"
            "    if ((int8_t)x < 0) {}\n"
            "    if ((short)x > 200) {}\n"
            "    if ((char)x < 0) {}\n"
            "}\n";
        check(narrowAfterClamp, settingsUnix64);
        ASSERT_EQUALS("[test.cpp:4:20] -> [test.cpp:5:20]: (style) Condition '(unsigned char)x>200' is always false [knownConditionTrueFalse]\n"
                      "[test.cpp:4:11] -> [test.cpp:6:19]: (style) Condition '(int8_t)x<0' is always false [knownConditionTrueFalse]\n"
                      "[test.cpp:4:20] -> [test.cpp:7:18]: (style) Condition '(short)x>200' is always false [knownConditionTrueFalse]\n"
                      "[test.cpp:4:11] -> [test.cpp:8:17]: (style) Condition '(char)x<0' is always false [knownConditionTrueFalse]\n",
                      errout_str());

        // Same bounds, reversed condition order and an implicit narrowing conversion.
        const char narrowAfterClampReversed[] =
            "typedef signed char int8_t;\n"
            "typedef unsigned char uint8_t;\n"
            "void f(int x) {\n"
            "    if (x > 100 || x < 0) return;\n"
            "    if ((uint8_t)x > 200) {}\n"
            "    if ((int8_t)x < 0) {}\n"
            "}\n"
            "void g(int x) {\n"
            "    if (x < 0 || x > 100) return;\n"
            "    uint8_t c = x;\n"
            "    if (c > 200) {}\n"
            "}\n";
        check(narrowAfterClampReversed, settingsUnix64);
        ASSERT_EQUALS("[test.cpp:4:11] -> [test.cpp:5:20]: (style) Condition '(unsigned char)x>200' is always false [knownConditionTrueFalse]\n"
                      "[test.cpp:4:22] -> [test.cpp:6:19]: (style) Condition '(int8_t)x<0' is always false [knownConditionTrueFalse]\n"
                      "[test.cpp:9:20] -> [test.cpp:11:11]: (style) Condition 'c>200' is always false [knownConditionTrueFalse]\n",
                      errout_str());

        // The narrowing cast is used inside the condition that holds the range facts, not in a
        // separate statement: the operands to the left of `&&`, `||` and `?:` are already evaluated.
        const char narrowInsideCondition[] =
            "typedef signed char int8_t;\n"
            "typedef unsigned char uint8_t;\n"
            "void f(int x) {\n"
            "    if (x >= 0 && x <= 100 && (uint8_t)x > 200) {}\n"
            "    if (x >= 0 && x <= 100 && (int8_t)x < 0) {}\n"
            "    if (x >= 0 && x <= 100 && (short)x > 200) {}\n"
            "    if (x < 0 || x > 100 || (uint8_t)x > 200) {}\n"
            "    while (x >= 0 && x <= 100 && (uint8_t)x > 200) x++;\n"
            "    int t = (x >= 0 && x <= 100) ? (uint8_t)x > 200 : 0;\n"
            "    int r = x >= 0 && x <= 100 && (uint8_t)x > 200;\n"
            "}\n";
        check(narrowInsideCondition, settingsUnix64);
        ASSERT_EQUALS("[test.cpp:4:21] -> [test.cpp:4:42]: (style) Condition '(unsigned char)x>200' is always false [knownConditionTrueFalse]\n"
                      "[test.cpp:5:11] -> [test.cpp:5:41]: (style) Condition '(int8_t)x<0' is always false [knownConditionTrueFalse]\n"
                      "[test.cpp:6:21] -> [test.cpp:6:40]: (style) Condition '(short)x>200' is always false [knownConditionTrueFalse]\n"
                      "[test.cpp:7:20] -> [test.cpp:7:40]: (style) Condition '(unsigned char)x>200' is always false [knownConditionTrueFalse]\n"
                      "[test.cpp:8:24] -> [test.cpp:8:45]: (style) Condition '(unsigned char)x>200' is always false [knownConditionTrueFalse]\n"
                      "[test.cpp:10:25] -> [test.cpp:10:46]: (style) Condition '(unsigned char)x>200' is always false [knownConditionTrueFalse]\n",
                      errout_str());

        const char signedToUnsigned[] =
            "void gtkpod(void *p) {\n"
            "    unsigned int position = (int)(long)p;\n"
            "    if (position == -1) {}\n"
            "    if (position == 4294967295u) {}\n"
            "}\n";
        check(signedToUnsigned, settingsUnix64);
        ASSERT_EQUALS("", errout_str());
        check(signedToUnsigned, settingsUnix64, false);
        ASSERT_EQUALS("", errout_str());

        // A signed variable compared against an unsigned constant of the same rank is converted to
        // unsigned, so the constant does not bound the variable: 0xFFFFFFFFu is -1 for 'int' and
        // 4294967295 cannot be reached at all.
        const char signedVariableUnsignedConstant[] =
            "void use(int);\n"
            "void f1(int x) { if (x >= 0x80000000u) { if (x < 0) use(1); } }\n"
            "void f2(int x) { if (x < 0x80000000u) return; if (x == -5) use(2); }\n"
            "void f3(int x) { if (x == 0xFFFFFFFFu) { if (x == -1) use(3); } }\n"
            "void f4(int x) { if (x < 4294967295u) return; if (x == -1) use(4); }\n"
            "void f5(int x) { if (x < 4294967295u) return; if (x == -2) use(5); }\n";
        check(signedVariableUnsignedConstant, settingsUnix64);
        ASSERT_EQUALS("[test.cpp:2:24] -> [test.cpp:2:48]: (style) Condition 'x<0' is always true [knownConditionTrueFalse]\n"
                      "[test.cpp:4:24] -> [test.cpp:4:48]: (style) Condition 'x==-1' is always true [knownConditionTrueFalse]\n"
                      "[test.cpp:5:24] -> [test.cpp:5:53]: (style) Condition 'x==-1' is always true [knownConditionTrueFalse]\n"
                      "[test.cpp:6:24] -> [test.cpp:6:53]: (style) Condition 'x==-2' is always false [knownConditionTrueFalse]\n",
                      errout_str());

        // An impossible bound below zero survives conversion to the unsigned image: after
        // 'x < -1' the excluded point maps onto the maximum of the unsigned type without wrapping, so
        // the range it established is not lost when the comparison's common type is unsigned.
        const char impossibleBoundCarried[] =
            "void use(int);\n"
            "void f1(int x) { if (x < -1) { if (x > 0xFFFFFFFEu) use(1); } }\n"
            "void f2(int x) { if (x < -1) { if (x == 0xFFFFFFFFu) use(2); } }\n";
        check(impossibleBoundCarried, settingsUnix64);
        ASSERT_EQUALS("[test.cpp:2:24] -> [test.cpp:2:38]: (style) Condition 'x>0xFFFFFFFEu' is always false [knownConditionTrueFalse]\n"
                      "[test.cpp:3:24] -> [test.cpp:3:38]: (style) Condition 'x==0xFFFFFFFFu' is always false [knownConditionTrueFalse]\n",
                      errout_str());

        // A bound of zero is not carried: 'x >= 0' impossible allows every negative x, whose images
        // span the whole unsigned type, so the image carries no information and the comparison keeps
        // no result. 'x == -1' really does satisfy 'x < 0', so no warning is correct here.
        check("void use(int);\n"
              "void c1(int x) { if (x < 0) { if ((unsigned)x == 0xFFFFFFFFu) use(1); } }\n"
              "void c2(int x) { if (x < 0) { if ((unsigned)x == 0xFFFFFFFEu) use(2); } }\n",
              settingsUnix64);
        ASSERT_EQUALS("", errout_str());

        // The image of the excluded bound must fit MathLib::bigint, so a 64-bit unsigned destination is
        // not carried and the result base gave on this shape is still missing.
        check("void use(int);\n"
              "void f(long long x) { if (x < -1) { if (x == 0xFFFFFFFFFFFFFFFFu) use(1); } }\n",
              settingsUnix64);
        TODO_ASSERT_EQUALS("[test.cpp:2:32] -> [test.cpp:2:51]: (style) Condition 'x==0xFFFFFFFFFFFFFFFFu' is always false [knownConditionTrueFalse]\n",
                           "",
                           errout_str());

        // A relational comparison in the unsigned domain selects a union of intervals in the signed
        // operand's own order, since '(unsigned)x >= 1' also holds for every negative x. A branch is
        // therefore bounded only when its set maps onto a single interval of the signed range, and a set
        // of one excluded point is kept as an impossible value rather than as a bound.
        const char unsignedDomainRelational[] =
            "void use(int);\n"
            "void m2(int x) { if (x < 1u || x >= 4294967295u) return; if (~x != 1) use(1); }\n"
            "void m3(int x) { if (x < 1u) return; if (x == 0) use(2); }\n"
            "void m4(int x) { if (x < 1u) return; if (x == 5) use(3); }\n"
            "void m9(int x) { if (x < 4294967295u) return; if (x == -1) use(4); }\n";
        check(unsignedDomainRelational, settingsUnix64);
        ASSERT_EQUALS("[test.cpp:3:24] -> [test.cpp:3:44]: (style) Condition 'x==0' is always false [knownConditionTrueFalse]\n"
                      "[test.cpp:5:24] -> [test.cpp:5:53]: (style) Condition 'x==-1' is always true [knownConditionTrueFalse]\n",
                      errout_str());

        // The unsigned constant need not be a literal: a variable, a const, a cast or a complement
        // expression carries the same unsigned-domain value and must be read in the operand's type.
        const char signedVariableNonLiteralUnsigned[] =
            "void use(int);\n"
            "void f1(int x) { unsigned u = 0xFFFFFFFFu; if (x == u) { if (x == -1) use(1); } }\n"
            "void f2(int x) { const unsigned M = 0xFFFFFFFFu; if (x == M) { if (x == -1) use(2); } }\n"
            "void f3(int x) { if (x == (unsigned)-1) { if (x == -1) use(3); } }\n"
            "void f4(int x) { if (x == ~0u) { if (x == -1) use(4); } }\n"
            "void f5(int x) { unsigned u = 0xFFFFFFFFu; if (x != u) return; if (x == -1) use(5); }\n"
            "int  f6(int x) { unsigned u = 0xFFFFFFFFu; if (x == u) { return 10 / (x + 1); } return 0; }\n";
        check(signedVariableNonLiteralUnsigned, settingsUnix64);
        ASSERT_EQUALS("[test.cpp:2:50] -> [test.cpp:2:64]: (style) Condition 'x==-1' is always true [knownConditionTrueFalse]\n"
                      "[test.cpp:3:56] -> [test.cpp:3:70]: (style) Condition 'x==-1' is always true [knownConditionTrueFalse]\n"
                      "[test.cpp:4:24] -> [test.cpp:4:49]: (style) Condition 'x==-1' is always true [knownConditionTrueFalse]\n"
                      "[test.cpp:5:24] -> [test.cpp:5:40]: (style) Condition 'x==-1' is always true [knownConditionTrueFalse]\n"
                      "[test.cpp:6:50] -> [test.cpp:6:70]: (style) Condition 'x==-1' is always true [knownConditionTrueFalse]\n",
                      errout_str());

        // The comparison uses the common type, which is at least 'int' and at least as wide as the
        // constant. A narrower signed operand is sign-extended first, so 0xFFFFu is not -1 for a
        // 'short' and no 'short' value equals it.
        const char signedOperandNarrowerThanConstant[] =
            "void use(int);\n"
            "void f1(short s) { if (s == 0xFFFFu) return; if (s == -1) use(1); }\n"
            "void f2(int x) { if (x == 0xFFFFFFFFul) return; if (x == -1) use(2); }\n"
            "void f3(signed char c) { if (c != 0xFFu) { if (c == -1) use(3); } }\n"
            "void f4(short s) { if (s >= 0x8000u) return; if (s == -1) use(4); }\n";
        check(signedOperandNarrowerThanConstant, settingsUnix64);
        ASSERT_EQUALS("[test.cpp:2:29]: (style) Comparing expression of type 'signed short' against value 65535. Condition is always false. [compareValueOutOfTypeRangeError]\n"
                      "[test.cpp:3:27]: (style) Comparing expression of type 'signed int' against value 4294967295. Condition is always false. [compareValueOutOfTypeRangeError]\n"
                      "[test.cpp:4:35]: (style) Comparing expression of type 'signed char' against value 255. Condition is always true. [compareValueOutOfTypeRangeError]\n"
                      // 's >= 0x8000u' holds exactly for the negative s, so the fall-through knows s >= 0.
                      "[test.cpp:5:26] -> [test.cpp:5:52]: (style) Condition 's==-1' is always false [knownConditionTrueFalse]\n",
                      errout_str());

        // The mirrored case: a signed constant compared with an unsigned operand. The constant is
        // converted to the operand's type, so '-1' is the maximum of that type and the operand never
        // takes the constant's own value.
        const char signedConstantUnsignedOperand[] =
            "void use(int);\n"
            "void f1(unsigned u) { if (u == -1) { if (u > 100u) use(1); } }\n"
            "void f2(unsigned u) { if (u != -1) return; if (u == 0xFFFFFFFFu) use(2); }\n"
            "void f3(unsigned u) { const unsigned M = 0xFFFFFFFFu; if (u == -1) { if (u == M) use(3); } }\n"
            "void f4(unsigned u) { if (u == -2) { if (u == 0xFFFFFFFEu) use(4); } }\n"
            "void f5(unsigned u) { if (-1 == u) { if (u == 0xFFFFFFFFu) use(5); } }\n";
        check(signedConstantUnsignedOperand, settingsUnix64);
        ASSERT_EQUALS("[test.cpp:2:29] -> [test.cpp:2:44]: (style) Condition 'u>100u' is always true [knownConditionTrueFalse]\n"
                      "[test.cpp:3:29] -> [test.cpp:3:50]: (style) Condition 'u==0xFFFFFFFFu' is always true [knownConditionTrueFalse]\n"
                      "[test.cpp:4:61] -> [test.cpp:4:76]: (style) Condition 'u==M' is always true [knownConditionTrueFalse]\n"
                      "[test.cpp:5:29] -> [test.cpp:5:44]: (style) Condition 'u==0xFFFFFFFEu' is always true [knownConditionTrueFalse]\n"
                      "[test.cpp:6:30] -> [test.cpp:6:44]: (style) Condition 'u==0xFFFFFFFFu' is always true [knownConditionTrueFalse]\n",
                      errout_str());

        const char narrowingSize[] =
            "typedef unsigned long size_t;\n"
            "void f(size_t len) {\n"
            "    if (len > 1) {\n"
            "        unsigned int end = (unsigned int)(len - 1);\n"
            "        if (end > 0) {}\n"
            "    }\n"
            "}\n";
        check(narrowingSize, settingsUnix64);
        ASSERT_EQUALS("", errout_str());
        check(narrowingSize, settingsUnix64, false);
        ASSERT_EQUALS("", errout_str());

        const char wideningUnsigned[] =
            "void f(unsigned int input) {\n"
            "    if (input == 0) return;\n"
            "    long long widened = (long long)input;\n"
            "    if (widened == 0) {}\n"
            "}\n";
        check(wideningUnsigned, settingsUnix64);
        const std::string wideningCpp = errout_str();
        ASSERT(wideningCpp.find("[test.cpp:2:15] -> [test.cpp:4:17]") != std::string::npos);
        ASSERT(wideningCpp.find("Condition 'widened==0' is always false [knownConditionTrueFalse]") != std::string::npos);
        check(wideningUnsigned, settingsUnix64, false);
        const std::string wideningC = errout_str();
        ASSERT(wideningC.find("[test.c:2:15] -> [test.c:4:17]") != std::string::npos);
        ASSERT(wideningC.find("Condition 'widened==0' is always false [knownConditionTrueFalse]") != std::string::npos);
    }

    void sizelessPodtypeConversions()
    {
        const Settings posixSettings = settingsBuilder().library("posix.cfg").severity(Severity::style)
                                       .platform(Platform::Type::Unix64).build();
        check("static long shim_enosys(long a) { return -1; }\n"
              "void f(void) {\n"
              "    pid_t ret = (pid_t)shim_enosys(0);\n"
              "    if (ret >= 0) {}\n"
              "    off_t o = (off_t)0;\n"
              "    if (o > 0) {}\n"
              "}\n", posixSettings);
        ASSERT_EQUALS("[test.cpp:4:13]: (style) Condition 'ret>=0' is always false [knownConditionTrueFalse]\n"
                      "[test.cpp:6:11]: (style) Condition 'o>0' is always false [knownConditionTrueFalse]\n",
                      errout_str());

        const char podtypeXml[] = "<?xml version=\"1.0\"?>\n<def>\n"
                                  "  <podtype name=\"gsize\" sign=\"u\"/>\n"
                                  "  <podtype name=\"gssize\" sign=\"s\"/>\n"
                                  "</def>";
        const Settings gtkSettings = settingsBuilder().severity(Severity::style).platform(Platform::Type::Unix64)
                                     .libraryxml(podtypeXml).build();
        check("static gssize get(gsize len) { return len; }\n"
              "void f(void) {\n"
              "    gssize length = get(3);\n"
              "    if (length < 0) {}\n"
              "}\n", gtkSettings);
        ASSERT_EQUALS("[test.cpp:4:16]: (style) Condition 'length<0' is always false [knownConditionTrueFalse]\n", errout_str());
        check("void f(gsize n) {\n"
              "    if (n == -1) {}\n"
              "}\n", gtkSettings);
        ASSERT_EQUALS("", errout_str());
    }


    void knownConditionCast() {
        check("void f(int i) {\n" // #9976
              "    if (i < 0 || (unsigned)i > 5) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("struct B {\n" // #12941
              "    virtual void f();\n"
              "};\n"
              "struct One : public B {};\n"
              "struct Two : public B {};\n"
              "void g(const B& b) {\n"
              "    const Two* two = nullptr;\n"
              "    const One* one = dynamic_cast<const One*>(&b);\n"
              "    if (one == nullptr)\n"
              "        two = dynamic_cast<const Two*>(&b);\n"
              "    if (two) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
    }

    void knownConditionIncrementLoop() { // #9808
        check("void f() {\n"
              "    int a = 0;\n"
              "    while (++a < 5) {}\n"
              "    if (a == 1) {}\n"
              "    std::cout << a;\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
    }

    void knownConditionAfterBailout() { // #12526
        check(
            "#include <list>\n"
            "int func()\n"
            "{\n"
            "  return VALUE_1;"
            "}\n"
            "\n"
            "struct S1 {\n"
            "  bool b{};\n"
            "};\n"
            "\n"
            "struct S {\n"
            "  void f(const std::list<int>& l) const\n"
            "  {\n"
            "    if (mS.b)\n"
            "      return;\n"
            "    for (int i : l)\n"
            "    {\n"
            "      (void)i;\n"
            "      if (mS.b)\n"
            "        continue;\n"
            "    }\n"
            "  }\n"
            "\n"
            "  S1 mS;\n"
            "};\n"
            );
        ASSERT_EQUALS("[test.cpp:13:11] -> [test.cpp:18:13]: (style) Condition 'mS.b' is always false [knownConditionTrueFalse]\n", errout_str());
    }

    void conditionInferenceProvenance() {
        const Settings settingsUnix64 = settingsBuilder().severity(Severity::style).platform(Platform::Type::Unix64).build();
        const Settings settingsUnix32 = settingsBuilder().severity(Severity::style).platform(Platform::Type::Unix32).build();

        check("void poplast(); void use(unsigned);\n"
              "struct Array {\n"
              "    unsigned length;\n"
              "    void remove(unsigned index) {\n"
              "        if (index == length - 1) poplast();\n"
              "        else if (index < length) use(index);\n"
              "    }\n"
              "};\n"
              "void call_remove(Array &a) { a.remove(0); }\n"
              "void call_remove_any(Array &a, unsigned index) { a.remove(index); }\n"
              "void call_remove_last(Array &a) { a.length = 1; a.remove(0); }\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());

        check("#define UINT_MAX 4294967295U\n"
              "void gtkpod(void *p) {\n"
              "    unsigned int position = (int)(long)p;\n"
              "    if (position == -1) {}\n"
              "    if (position == UINT_MAX) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());
        check("#define UINT_MAX 4294967295U\n"
              "void gtkpod(void *p) {\n"
              "    unsigned int position = (int)(long)p;\n"
              "    if (position == -1) {}\n"
              "    if (position == UINT_MAX) {}\n"
              "}\n", settingsUnix64, false);
        ASSERT_EQUALS("", errout_str());
        check("#define UINT_MAX 4294967295U\n"
              "void gtkpod32(void *p) {\n"
              "    unsigned int position = (int)(long)p;\n"
              "    if (position == -1) {}\n"
              "    if (position == UINT_MAX) {}\n"
              "}\n", settingsUnix32);
        ASSERT_EQUALS("", errout_str());
        check("#define UINT_MAX 4294967295U\n"
              "void gtkpod32_c(void *p) {\n"
              "    unsigned int position = (int)(long)p;\n"
              "    if (position == -1) {}\n"
              "    if (position == UINT_MAX) {}\n"
              "}\n", settingsUnix32, false);
        ASSERT_EQUALS("", errout_str());
        check("void known_sentinel32() {\n"
              "    unsigned int position = (int)(long)-1;\n"
              "    if (position == -1) {}\n"
              "}\n", settingsUnix32);
        ASSERT_EQUALS("[test.cpp:3:18]: (style) Condition 'position==-1' is always true [knownConditionTrueFalse]\n", errout_str());

        check("void known_sentinel() {\n"
              "    unsigned int position = (int)(long)-1;\n"
              "    if (position == -1) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:3:18]: (style) Condition 'position==-1' is always true [knownConditionTrueFalse]\n", errout_str());
        check("void known_sentinel_c() {\n"
              "    unsigned int position = (int)(long)-1;\n"
              "    if (position == -1) {}\n"
              "}\n", settingsUnix64, false);
        ASSERT_EQUALS("[test.c:3:18]: (style) Condition 'position==-1' is always true [knownConditionTrueFalse]\n", errout_str());
        const char pointExclusionCode[] =
            "void excluded_signed_point(int value) {\n"
            "    if (value != -1) {\n"
            "        unsigned int converted = (unsigned int)value;\n"
            "        if (converted == 4294967295U) {}\n"
            "    }\n"
            "}\n"
            "void noninjective_exclusion(int value) {\n"
            "    if (value != -1) {\n"
            "        unsigned char narrowed = (unsigned char)value;\n"
            "        if (narrowed == 255) {}\n"
            "    }\n"
            "}\n";
        check(pointExclusionCode, settingsUnix64);
        ASSERT_EQUALS("[test.cpp:2:15] -> [test.cpp:4:23]: (style) Condition 'converted==4294967295U' is always false [knownConditionTrueFalse]\n", errout_str());
        check(pointExclusionCode, settingsUnix64, false);
        ASSERT_EQUALS("[test.c:2:15] -> [test.c:4:23]: (style) Condition 'converted==4294967295U' is always false [knownConditionTrueFalse]\n", errout_str());

        check("typedef unsigned long size_t;\n"
              "void narrowed_size() {\n"
              "    size_t len = 4294967297ULL;\n"
              "    unsigned int position = (unsigned int)(len - 1);\n"
              "    if (position > 0) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:5:18]: (style) Condition 'position>0' is always false [knownConditionTrueFalse]\n", errout_str());
        check("typedef unsigned long size_t;\n"
              "void narrowed_size_c() {\n"
              "    size_t len = 4294967297ULL;\n"
              "    unsigned int position = (unsigned int)(len - 1);\n"
              "    if (position > 0) {}\n"
              "}\n", settingsUnix64, false);
        ASSERT_EQUALS("[test.c:5:18]: (style) Condition 'position>0' is always false [knownConditionTrueFalse]\n", errout_str());

        check("typedef unsigned long size_t;\n"
              "void unknown_narrowed_size(size_t len) {\n"
              "    unsigned int position = (unsigned int)(len - 1);\n"
              "    if (position > 0) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());
        check("typedef unsigned long size_t;\n"
              "void unknown_narrowed_size_c(size_t len) {\n"
              "    unsigned int position = (unsigned int)(len - 1);\n"
              "    if (position > 0) {}\n"
              "}\n", settingsUnix64, false);
        ASSERT_EQUALS("", errout_str());

        check("void compare_ternary_lhs(int result) {\n"
              "    if (result == ((0) ? 315 : (-1-1u))) {}\n"
              "}\n"
              "void compare_ternary_rhs(int result) {\n"
              "    if (((0) ? 315 : (-1-1u)) == result) {}\n"
              "}\n"
              "void compare_ternary_swapped_lhs(int result) {\n"
              "    if (result == ((0) ? (-1-1u) : 315)) {}\n"
              "}\n"
              "void compare_ternary_swapped_rhs(int result) {\n"
              "    if (((0) ? (-1-1u) : 315) == result) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());

        check("void compare_ternary_c_lhs(int result) {\n"
              "    if (result == ((0) ? 315 : (-1-1u))) {}\n"
              "}\n"
              "void compare_ternary_c_rhs(int result) {\n"
              "    if (((0) ? 315 : (-1-1u)) == result) {}\n"
              "}\n"
              "void compare_ternary_c_swapped_lhs(int result) {\n"
              "    if (result == ((0) ? (-1-1u) : 315)) {}\n"
              "}\n"
              "void compare_ternary_c_swapped_rhs(int result) {\n"
              "    if (((0) ? (-1-1u) : 315) == result) {}\n"
              "}\n", settingsUnix64, false);
        ASSERT_EQUALS("", errout_str());

        check("void compare_known_ternary() {\n"
              "    int result = -2;\n"
              "    if (result != ((0) ? 315 : (-1-1u))) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:3:16]: (style) Condition 'result!=((0)?315:(-1-1u))' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void compare_known_ternary_c() {\n"
              "    int result = -2;\n"
              "    if (result != ((0) ? 315 : (-1-1u))) {}\n"
              "}\n", settingsUnix64, false);
        ASSERT_EQUALS("[test.c:3:16]: (style) Condition 'result!=((0)?315:(-1-1u))' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void plain_unsigned_expression() {\n"
              "    if (-1-1u == 4294967294U) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:2:15]: (style) Condition '-1-1u==4294967294U' is always true [knownConditionTrueFalse]\n", errout_str());

        check("void plain_unsigned_expression_c() {\n"
              "    if (-1-1u == 4294967294U) {}\n"
              "}\n", settingsUnix64, false);
        ASSERT_EQUALS("[test.c:2:15]: (style) Condition '-1-1u==4294967294U' is always true [knownConditionTrueFalse]\n", errout_str());

        check("void s3backer_guard() {\n"
              "    if ((unsigned int)(4294967295U*.666666)==2863308666U) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:2:44]: (style) Condition '(unsigned int)(4294967295U*0.666666)==2863308666U' is always true [knownConditionTrueFalse]\n", errout_str());

        check("void s3backer_guard_c() {\n"
              "    if ((unsigned int)(4294967295U*.666666)==2863308666U) {}\n"
              "}\n", settingsUnix64, false);
        ASSERT_EQUALS("[test.c:2:44]: (style) Condition '(unsigned int)(4294967295U*0.666666)==2863308666U' is always true [knownConditionTrueFalse]\n", errout_str());

        check("extern unsigned long getlength(); extern void use(int);\n"
              "void f() {\n"
              "    int length = (int)getlength();\n"
              "    if (length != 1)\n"
              "        if (length == 1) use(length);\n"
              "}\n"
              "void g() {\n"
              "    int length = (int)getlength();\n"
              "    if (length != 1)\n"
              "        if (1 == length) use(length);\n"
              "}\n"
              "void h() {\n"
              "    int length = (int)getlength();\n"
              "    if (length != 1)\n"
              "        if (length != 1) use(length);\n"
              "}\n"
              "void j() {\n"
              "    int length = (int)getlength();\n"
              "    if (length != 1)\n"
              "        if (1 != length) use(length);\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:4:16] -> [test.cpp:5:20]: (style) Condition 'length==1' is always false [knownConditionTrueFalse]\n"
                      "[test.cpp:9:16] -> [test.cpp:10:15]: (style) Condition '1==length' is always false [knownConditionTrueFalse]\n"
                      "[test.cpp:14:16] -> [test.cpp:15:20]: (style) Condition 'length!=1' is always true [knownConditionTrueFalse]\n"
                      "[test.cpp:19:16] -> [test.cpp:20:15]: (style) Condition '1!=length' is always true [knownConditionTrueFalse]\n", errout_str());

        check("extern unsigned long getlength(); extern void use(int);\n"
              "void oce() {\n"
              "    int length = (int)getlength();\n"
              "    if (length!=1)\n"
              "        if (getlength()!=0)\n"
              "            if ((length==1 && getlength()) || (length==2 && getlength()))\n"
              "                use(length);\n"
              "}\n", settingsUnix64);
        const std::string oceOutput = errout_str();
        ASSERT(oceOutput.find("Condition 'length==1' is always false [knownConditionTrueFalse]") != std::string::npos);
        ASSERT(oceOutput.find("[test.cpp:4:") != std::string::npos);
        ASSERT(oceOutput.find(" -> ") != std::string::npos);
        check("extern unsigned long getlength(); extern void use(int);\n"
              "void oce_reversed_exclusion() {\n"
              "    int length = (int)getlength();\n"
              "    if (length != 1) {\n"
              "        if (1 == length) use(length);\n"
              "        if (1 != length) use(length);\n"
              "    }\n"
              "}\n", settingsUnix64);
        const std::string reversedExclusionOutput = errout_str();
        ASSERT(reversedExclusionOutput.find("Condition '1==length' is always false [knownConditionTrueFalse]") != std::string::npos);
        ASSERT(reversedExclusionOutput.find("Condition '1!=length' is always true [knownConditionTrueFalse]") != std::string::npos);
        ASSERT(reversedExclusionOutput.find("[test.cpp:4:") != std::string::npos);
        ASSERT(reversedExclusionOutput.find(" -> ") != std::string::npos);

        check("extern unsigned long getlength(); extern void use(int);\n"
              "void range_without_exclusion() {\n"
              "    int length = (int)getlength();\n"
              "    if (length >= 0)\n"
              "        if (length == 1) use(length);\n"
              "}\n"
              "void exclude_a_different_point() {\n"
              "    int length = (int)getlength();\n"
              "    if (length != 2)\n"
              "        if (length == 1) use(length);\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());

        check("extern unsigned long getlength(); extern void use(int);\n"
              "void mutation_invalidates_exclusion() {\n"
              "    int length = (int)getlength();\n"
              "    if (length != 1) {\n"
              "        length = 1;\n"
              "        if (length == 1) use(length);\n"
              "    }\n"
              "}\n", settingsUnix64);
        const std::string mutationOutput = errout_str();
        ASSERT(mutationOutput.find("Condition 'length==1' is always true [knownConditionTrueFalse]") != std::string::npos);
        ASSERT_EQUALS(std::string::npos, mutationOutput.find("[test.cpp:4:16] ->"));

        check("extern unsigned long getlength(); extern void use(int);\n"
              "void incompatible_paths(bool selector) {\n"
              "    int length = (int)getlength();\n"
              "    if (selector && length != 1) use(0);\n"
              "    if (!selector && length == 1) use(length);\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());

        check("void use(int);\n"
              "struct Scope { unsigned short sp; };\n"
              "void pop_n(Scope *s, int n) {\n"
              "    if ((int)s->sp-n < 0) use(1);\n"
              "    s->sp -= n;\n"
              "}\n"
              "void call_pop(Scope *s, int n) {\n"
              "    pop_n(s, n);\n"
              "    if (n == 0) use(0);\n"
              "}\n"
              "void caller_n0(Scope *s) { call_pop(s, 0); }\n"
              "void caller_n1(Scope *s) { call_pop(s, 1); }\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());

        check("struct Scope { unsigned short sp; };\n"
              "void use(int);\n"
              "void local_n0(Scope *s, int n) {\n"
              "    if (n == 0)\n"
              "        if ((int)s->sp - n < 0) use(1);\n"
              "}\n"
              "void local_sp0_n1(Scope *s) {\n"
              "    s->sp = 0;\n"
              "    if ((int)s->sp - 1 < 0) use(1);\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:4:11] -> [test.cpp:5:28]: (style) Condition '(int)s->sp-n<0' is always false [knownConditionTrueFalse]\n"
                      "[test.cpp:9:24]: (style) Condition '(int)s->sp-1<0' is always true [knownConditionTrueFalse]\n", errout_str());

        check("void use(int);\n"
              "struct Scope { unsigned short sp; };\n"
              "void pop_n(Scope *s, int n) {\n"
              "    if ((int)s->sp-n < 0) use(1);\n"
              "}\n"
              "void caller_underflow(Scope *s) {\n"
              "    s->sp = 0;\n"
              "    pop_n(s, 1);\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());
    }

    void knownConditionIncDecOperator() {
        check(
            "void f() {\n"
            "    unsigned int d = 0;\n"
            "    for (int i = 0; i < 4; ++i) {\n"
            "        if (i < 3)\n"
            "            ++d;\n"
            "        else if (--d == 0)\n"
            "            ;\n"
            "    }\n"
            "}\n");
        ASSERT_EQUALS("", errout_str());
    }

    void knownConditionFloating() {
        check("void foo() {\n"   // #11199
              "    float f = 1.0;\n"
              "    if (f > 1.0f) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:11]: (style) Condition 'f>1.0f' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void foo() {\n"     // #11199
              "    float f = 1.0;\n"
              "    if (f > 1.0L) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:11]: (style) Condition 'f>1.0L' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void foo() {\n"   // #11199
              "    float f = 1.0f;\n"
              "    if (f > 1.0) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:11]: (style) Condition 'f>1.0' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void foo() {\n"     // #11199
              "    float f = 1.0f;\n"
              "    if (f > 1.0L) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:11]: (style) Condition 'f>1.0L' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void foo() {\n"     // #11199
              "    float f = 1.0L;\n"
              "    if (f > 1.0) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:11]: (style) Condition 'f>1.0' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void foo() {\n"     // #11199
              "    float f = 1.0L;\n"
              "    if (f > 1.0f) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:11]: (style) Condition 'f>1.0f' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void foo() {\n"   // #11201
              "    float f = 0x1.4p+3;\n" // hex fraction 1.4 (decimal 1.25) scaled by 2^3, that is 10.0
              "    if (f > 9.9) {}\n"
              "    if (f < 9.9) {}\n"
              "}\n");
        ASSERT_EQUALS(
            "[test.cpp:3:11]: (style) Condition 'f>9.9' is always true [knownConditionTrueFalse]\n"
            "[test.cpp:4:11]: (style) Condition 'f<9.9' is always false [knownConditionTrueFalse]\n",
            errout_str());

        check("void foo() {\n" // #12330
              "    double d = 1.0;\n"
              "    if (d < 0.0) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:11]: (style) Condition 'd<0.0' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void foo() {\n"     // #12330
              "    long double ld = 1.0;\n"
              "    if (ld < 0.0) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:12]: (style) Condition 'ld<0.0' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void foo() {\n"     // #12330
              "    float f = 1.0;\n"
              "    if (f < 0.0) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:3:11]: (style) Condition 'f<0.0' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void foo() {\n"     // #12774
              "    float f = 1.0f;\n"
              "    if (f > 1.01f) {}\n"
              "}\n");
        ASSERT_EQUALS(
            "[test.cpp:3:11]: (style) Condition 'f>1.01f' is always false [knownConditionTrueFalse]\n",
            errout_str());

        check("void foo() {\n"     // #12774
              "    float f = 1.0;\n"
              "    if (f > 1.01) {}\n"
              "}\n");
        ASSERT_EQUALS(
            "[test.cpp:3:11]: (style) Condition 'f>1.01' is always false [knownConditionTrueFalse]\n",
            errout_str());

        check("void foo() {\n"
              "    float f = 1.0f;\n"
              "    if (f > 1) {}\n"
              "}\n");
        ASSERT_EQUALS(
            "[test.cpp:3:11]: (style) Condition 'f>1' is always false [knownConditionTrueFalse]\n",
            errout_str());

        check("void foo() {\n" // #13508
              "    float f = 1.0f;\n"
              "    if (f > 1.00f) {}\n"
              "}\n");
        TODO_ASSERT_EQUALS(
            "[test.cpp:3]: (style) Condition 'f>1.00f' is always false\n",
            "",
            errout_str());

        check("void foo() {\n"
              "    float f = 1.0;\n"
              "    if (f > 1) {}\n"
              "}\n");
        ASSERT_EQUALS(
            "[test.cpp:3:11]: (style) Condition 'f>1' is always false [knownConditionTrueFalse]\n",
            errout_str());

        check("void foo() {\n"// #13508
              "    float f = 1.0;\n"
              "    if (f > 1.00) {}\n"
              "}\n");
        TODO_ASSERT_EQUALS(
            "[test.cpp:3]: (style) Condition 'f>1.00' is always false\n",
            "",
            errout_str());

        check("void foo() {\n" // #13506
              "    float nf = -1.0;\n"
              "    if (nf > +1.0) {}\n"
              "}\n");
        ASSERT_EQUALS(
            "[test.cpp:3:12]: (style) Condition 'nf>+1.0' is always false [knownConditionTrueFalse]\n",
            errout_str());
        check("void foo() {\n" // #11200
              "    float f = 1.0;\n"
              "    if (f > -1.0) {}\n"
              "}\n");
        ASSERT_EQUALS(
            "[test.cpp:3:11]: (style) Condition 'f>-1.0' is always true [knownConditionTrueFalse]\n",
            errout_str());

        check("void foo() {\n" // #13508
              "    float f = 1.0;\n"
              "    if (f > 1.0) {}\n"
              "}\n");
        TODO_ASSERT_EQUALS(
            "[test.cpp:3]: (style) Condition 'f>1.0' is always true\n",
            "",
            errout_str());

        check("void foo() {\n" // #11200
              "    float pf = +1.0;\n"
              "    if (pf > -1.0) {}\n"
              "}\n");
        ASSERT_EQUALS(
            "[test.cpp:3:12]: (style) Condition 'pf>-1.0' is always true [knownConditionTrueFalse]\n",
            errout_str());

        check("void foo() {\n" // #13508
              "    float pf = +1.0;\n"
              "    if (pf > 1.0) {}\n"
              "}\n");
        TODO_ASSERT_EQUALS(
            "[test.cpp:3]: (style) Condition 'pf>1.0' is always true\n",
            "",
            errout_str());

        check("void foo() {\n" // #11200
              "    float nf = -1.0;\n"
              "    if (nf > 1.0) {}\n"
              "}\n");
        ASSERT_EQUALS(
            "[test.cpp:3:12]: (style) Condition 'nf>1.0' is always false [knownConditionTrueFalse]\n",
            errout_str());

        check("void foo() {\n" // / #13508
              "    float nf = -1.0;\n"
              "    if (nf > -1.0) {}\n"
              "}\n");
        TODO_ASSERT_EQUALS(
            "[test.cpp:3]: (style) Condition 'nf>-1.0' is always false\n",
            "",
            errout_str());
    }

    // TODO: a comparison of two expressions without values should decide the comparisons of the pair
    // that move a constant to the other side: "(x + 1) < w[0]" is "x < w[0] - 1". At the normal check
    // level the forward analysis forks on a few unknown conditions only, so the condition has to be
    // decided for the analysis of the conditional value of z to go on into the right hand side of the
    // "&&" (reduced from rpp local_binary_pattern.cpp, DACA report for PR #8899).
    void knownConditionRecordedComparison() {
        const Settings settings = settingsBuilder().severity(Severity::style).checkLevel(Settings::CheckLevel::normal).build();
        check("void f(const unsigned char* in, const unsigned int* w, int y, int x, int z, int c, unsigned char* n) {\n"
              "    if (x < w[0] - 1 && x > 0 && z > 0) {\n"
              "        if (z >= y) {\n"
              "            for (int i = 0; i < c; i++) {\n"
              "                if ((x - 1) >= 0 && (z - 1) >= 0)\n"
              "                    n[i] = in[0];\n"
              "                else\n"
              "                    n[i] = 0;\n"
              "                if ((z - 1) >= 0)\n"
              "                    n[i] = in[1];\n"
              "                else\n"
              "                    n[i] = 0;\n"
              "                if ((x + 1) < w[0] && (z - 1) >= 0)\n"
              "                    n[i] = in[2];\n"
              "                else\n"
              "                    n[i] = 0;\n"
              "            }\n"
              "        }\n"
              "    }\n"
              "}\n", settings);
        TODO_ASSERT_EQUALS("[test.cpp:2:27] -> [test.cpp:5:29]: (style) Condition '(x-1)>=0' is always true [knownConditionTrueFalse]\n"
                           "[test.cpp:2:36] -> [test.cpp:5:45]: (style) Condition '(z-1)>=0' is always true [knownConditionTrueFalse]\n"
                           "[test.cpp:2:36] -> [test.cpp:9:29]: (style) Condition '(z-1)>=0' is always true [knownConditionTrueFalse]\n"
                           "[test.cpp:5:45] -> [test.cpp:13:47]: (style) Condition '(z-1)>=0' is always true [knownConditionTrueFalse]\n",
                           "[test.cpp:2:27] -> [test.cpp:5:29]: (style) Condition '(x-1)>=0' is always true [knownConditionTrueFalse]\n"
                           "[test.cpp:2:36] -> [test.cpp:5:45]: (style) Condition '(z-1)>=0' is always true [knownConditionTrueFalse]\n"
                           "[test.cpp:2:36] -> [test.cpp:9:29]: (style) Condition '(z-1)>=0' is always true [knownConditionTrueFalse]\n",
                           errout_str());

        // a comparison that moves a different constant does not follow, nor one of a changed operand
        check("void f(const unsigned char* in, const unsigned int* w, int y, int x, int z, int c, unsigned char* n) {\n"
              "    if (x < w[0] - 1 && x > 0 && z > 0) {\n"
              "        if (z >= y) {\n"
              "            for (int i = 0; i < c; i++) {\n"
              "                if ((x - 1) >= 0 && (z - 1) >= 0)\n"
              "                    n[i] = in[0];\n"
              "                else\n"
              "                    n[i] = 0;\n"
              "                if ((z - 1) >= 0)\n"
              "                    n[i] = in[1];\n"
              "                else\n"
              "                    n[i] = 0;\n"
              "                if ((x + 2) < w[0] && (z - 1) >= 0)\n"
              "                    n[i] = in[2];\n"
              "                else\n"
              "                    n[i] = 0;\n"
              "            }\n"
              "        }\n"
              "    }\n"
              "}\n", settings);
        ASSERT_EQUALS("[test.cpp:2:27] -> [test.cpp:5:29]: (style) Condition '(x-1)>=0' is always true [knownConditionTrueFalse]\n"
                      "[test.cpp:2:36] -> [test.cpp:5:45]: (style) Condition '(z-1)>=0' is always true [knownConditionTrueFalse]\n"
                      "[test.cpp:2:36] -> [test.cpp:9:29]: (style) Condition '(z-1)>=0' is always true [knownConditionTrueFalse]\n",
                      errout_str());

        check("void f(const unsigned char* in, const unsigned int* w, int y, int x, int z, int c, unsigned char* n) {\n"
              "    if (x < w[0] - 1 && x > 0 && z > 0) {\n"
              "        if (z >= y) {\n"
              "            for (int i = 0; i < c; i++) {\n"
              "                if ((x - 1) >= 0 && (z - 1) >= 0)\n"
              "                    n[i] = in[0];\n"
              "                else\n"
              "                    n[i] = 0;\n"
              "                if ((z - 1) >= 0)\n"
              "                    n[i] = in[1];\n"
              "                else\n"
              "                    n[i] = 0;\n"
              "                x++;\n"
              "                if ((x + 1) < w[0] && (z - 1) >= 0)\n"
              "                    n[i] = in[2];\n"
              "                else\n"
              "                    n[i] = 0;\n"
              "            }\n"
              "        }\n"
              "    }\n"
              "}\n", settings);
        ASSERT_EQUALS("[test.cpp:2:36] -> [test.cpp:5:45]: (style) Condition '(z-1)>=0' is always true [knownConditionTrueFalse]\n"
                      "[test.cpp:2:36] -> [test.cpp:9:29]: (style) Condition '(z-1)>=0' is always true [knownConditionTrueFalse]\n",
                      errout_str());
    }

    void knownConditionLogicalOperandWithUnsignedPodType() {
        // '&&' and '||' only promote their operands, so a value must reach the operator even when the
        // two operand types have no common integral type (motif's Boolean is an unsigned podtype).
        const Settings s = settingsBuilder(settings0).library("motif.cfg").build();
        check("struct AppRes { Boolean no_sync; };\n"
              "static struct AppRes appres;\n"
              "void f(void) {\n"
              "    if (1 || appres.no_sync) {}\n"
              "}\n", s);
        ASSERT_EQUALS("[test.cpp:4:11]: (style) Condition '1||appres.no_sync' is always true [knownConditionTrueFalse]\n", errout_str());
    }

    void knownConditionUnrelatedAssumptionNote() {
        // The error path must not pick up an assumption from an unrelated condition that happened to
        // be assumed while following the value. Only the note for the value's own condition belongs.
        setMultiline();
        Settings s = settings0;
        s.templateLocation = "{file}:{line}:note:{info}\n";

        check("void* g(void* data, int length);\n"
              "void* f(void* data, int length) {\n"
              "    if (data == NULL) return 0;\n"
              "    if (length + 40 > 65535) return 0;\n"
              "    if (data != NULL) return data;\n"
              "    return 0;\n"
              "}\n", s);
        ASSERT_EQUALS("[test.cpp:5:14]: style: Condition 'data!=NULL' is always true [knownConditionTrueFalse]\n"
                      "[test.cpp:3:14]: note: Assuming that condition 'data==NULL' is not redundant\n"
                      "[test.cpp:5:14]: note: Condition 'data!=NULL' is always true\n",
                      errout_str());
    }

    void unsignedArithmeticNoWrap()
    {
        const Settings settingsUnix64 = settingsBuilder().severity(Severity::style).platform(Platform::Type::Unix64).build();
        const Settings settingsUnix32 = settingsBuilder().severity(Severity::style).platform(Platform::Type::Unix32).build();
        const Settings settingsUnix64Std = settingsBuilder().library("std.cfg").severity(Severity::style)
                                           .platform(Platform::Type::Unix64).build();

        check("int safe_subtraction(unsigned int count) {\n"
              "    if (count < 2) return 0;\n"
              "    if (count - 1 > 0) return 1;\n"
              "    return 0;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:15] -> [test.cpp:3:19]: (style) Condition 'count-1>0' is always true [knownConditionTrueFalse]\n", errout_str());
        check("void safe_subtraction_boundary(unsigned int x) {\n"
              "    if (x < 1u) return;\n"
              "    if (x - 1u == 4294967295u) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());

        check("void compound_after_cast(int x) {\n"
              "    unsigned y = (unsigned char)x;\n"
              "    y -= 1;\n"
              "    if (y > 255) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());
        check("void decrement_after_cast(int x) {\n"
              "    unsigned y = (unsigned char)x;\n"
              "    y--;\n"
              "    if (y > 255) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());
        check("unsigned long compound_after_cast_ge(unsigned short n) {\n"
              "    unsigned long r = (unsigned short)n;\n"
              "    r -= 1;\n"
              "    if (r >= 65535) return 0;\n"
              "    return r;\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());
        check("void compound_after_condition(unsigned y) {\n"
              "    if (y > 255) return;\n"
              "    y -= 1;\n"
              "    if (y > 255) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());

        check("void wrapping_subtraction_boundary(unsigned int x) {\n"
              "    if (x - 1u == 4294967295u) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());
        check("void possible_upper_zero_wrap(unsigned int len) {\n"
              "    if (len > 0) return;\n"
              "    if (len - 1u > 100u) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:3:18]: (style) Condition 'len-1u>100u' is always true [knownConditionTrueFalse]\n", errout_str());
        check("void possible_upper_zero_wrap_c(unsigned int len) {\n"
              "    if (len > 0) return;\n"
              "    if (len - 1u > 100u) {}\n"
              "}\n", settingsUnix64, false);
        ASSERT_EQUALS("[test.c:3:18]: (style) Condition 'len-1u>100u' is always true [knownConditionTrueFalse]\n", errout_str());
        check("void non_dominating_guard(bool flag, unsigned int x) {\n"
              "    if (flag) {\n"
              "        if (x < 1u) return;\n"
              "    }\n"
              "    if (x - 1u == 4294967295u) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());

        check("int safe_addition(unsigned int value) {\n"
              "    if (value < 10) {\n"
              "        if (value + 1 > 10) return 1;\n"
              "    }\n"
              "    return 0;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:15] -> [test.cpp:3:23]: (style) Condition 'value+1>10' is always false [knownConditionTrueFalse]\n", errout_str());

        check("int tinyexr_range(unsigned long size) {\n"
              "    if (size < 6) return 0;\n"
              "    unsigned long offset = 2;\n"
              "    if (size - offset < 4) return 1;\n"
              "    return 0;\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:2:14] -> [test.cpp:4:23]: (style) Condition 'size-offset<4' is always false [knownConditionTrueFalse]\n", errout_str());

        // The reviewer example from C260: the guard bounds the operand below the subtrahend, so the
        // unsigned subtraction wraps for every remaining value and its result interval is known.
        check("void use(int);\n"
              "void f(unsigned v) {\n"
              "    if (v > 10) return;\n"
              "    if (v - 11u == 0) use(1);\n"
              "    if (v - 11u != 0) use(2);\n"
              "    if (v - 11u > 100) use(3);\n"
              "    if (v - 11u < 0xFFFFFFF0u) use(4);\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:4:17]: (style) Condition 'v-11u==0' is always false [knownConditionTrueFalse]\n"
                      "[test.cpp:5:17]: (style) Condition 'v-11u!=0' is always true [knownConditionTrueFalse]\n"
                      "[test.cpp:6:17]: (style) Condition 'v-11u>100' is always true [knownConditionTrueFalse]\n"
                      "[test.cpp:7:17]: (style) Condition 'v-11u<0xFFFFFFF0u' is always false [knownConditionTrueFalse]\n",
                      errout_str());
        // Multiple call paths give alternative operand ranges, so the wrapped interval is their
        // union; intersecting them reported a condition that is neither always true nor always false.
        check("void use(int);\n"
              "static void g(unsigned v) {\n"
              "    if (v > 10) return;\n"
              "    if (v - 11u < 4294967289u) use(1);\n"
              "}\n"
              "void h1(unsigned a) { if (a <= 6) g(a); }\n"
              "void h2(unsigned b) { if (b >= 4 && b <= 10) g(b); }\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());

        check("void use(int);\n"
              "void f(unsigned v) {\n"
              "    if (v > 10) return;\n"
              "    unsigned w = v - 11u;\n"
              "    if (w == 0) use(1);\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:5:11]: (style) Condition 'w==0' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void use(int);\n"
              "void f6(unsigned char c) {\n"
              "    unsigned s = c;\n"
              "    if (s + 1u == 0u) use(4);\n"
              "}\n"
              "void f4(unsigned long n) {\n"
              "    for (unsigned long i = 0; i < n; i++) {\n"
              "        if (i + 1 == 0) use(3);\n"
              "    }\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:4:16]: (style) Condition 's+1u==0u' is always false [knownConditionTrueFalse]\n"
                      "[test.cpp:8:19]: (style) Condition 'i+1==0' is always false [knownConditionTrueFalse]\n",
                      errout_str());

        check("void use(int);\n"
              "void unguarded_assignment_wrap(unsigned long n) {\n"
              "    unsigned long i = n - 1;\n"
              "    if (i + 1 == 0) use(3);\n"
              "}\n"
              "void full_range_wrap(unsigned u) {\n"
              "    if (u + 1u == 0u) use(1);\n"
              "}\n"
              "void possible_subtraction_wrap(unsigned x, unsigned y) {\n"
              "    if (x < 10u && y < 20u && x - y > 100u) use(2);\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());

        check("void wrap_cases(int value) {\n"
              "    if ((unsigned int)value - 1u == 4294967295u) {}\n"
              "    if ((unsigned int)value + 1u == 0u) {}\n"
              "    if ((unsigned int)value * 2u > 1u) {}\n"
              "}\n");
        ASSERT_EQUALS("", errout_str());
        check("void wrap_check_less_than_addend(unsigned x) {\n"
              "    if (x + 1u < 1u) {}\n"
              "    if (x + 2u < 2u) {}\n"
              "    if (x + 1u <= 1u) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());
        // The same wrap check written with the constant on the left or negated, and the mirrored
        // relations, must be recognized too.
        check("void wrap_check_operand_order(unsigned a, unsigned b) {\n"
              "    if (1u > a + 1u) {}\n"
              "    if (1u >= b + 1u) {}\n"
              "    if (a + 1u > 1u) {}\n"
              "    if (1u < b + 1u) {}\n"
              "    if (2u > a + 2u) {}\n"
              "    if (2u <= b + 2u) {}\n"
              "    if (a + 2u >= 2u) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());
        // A type too narrow to reach the type's maximum cannot wrap, so the proof still applies.
        check("void wrap_check_narrow(unsigned char a) {\n"
              "    if (1u > a + 1u) {}\n"
              "    if (a + 5u >= 5u) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:2:12]: (style) Condition '1u>a+1u' is always false [knownConditionTrueFalse]\n"
                      "[test.cpp:3:16]: (style) Condition 'a+5u>=5u' is always true [knownConditionTrueFalse]\n",
                      errout_str());

        // The substituted type of a template argument differs between instantiations, so the range of
        // one instantiation's type must not decide a condition in the body they share.
        check("void use(long);\n"
              "template<class T> void store(long v) {\n"
              "    long y = static_cast<T>(v);\n"
              "    if (y > 255) use(y);\n"
              "}\n"
              "void a(long v) { store<unsigned char>(v); store<unsigned int>(v); }\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());
        check("void use(long);\n"
              "template<class T> void store(long v) {\n"
              "    long y = static_cast<T>(v);\n"
              "    if (y > 255) use(y);\n"
              "}\n"
              "void a(long v) { store<unsigned char>(v); }\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());
        // The same in a C-style cast: the type tokens are template arguments, not concrete types.
        check("void use(long);\n"
              "template<class T> void store(long v) {\n"
              "    long y = (T)v;\n"
              "    if (y > 255) use(y);\n"
              "}\n"
              "void a(long v) { store<unsigned char>(v); store<unsigned int>(v); }\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());
        // A concrete type in a template body is not a template argument and keeps its range proof.
        check("void use(long);\n"
              "template<class T> void concrete(long v) {\n"
              "    long y = static_cast<unsigned char>(v);\n"
              "    if (y > 255) use(y);\n"
              "}\n"
              "void a(long v) { concrete<unsigned int>(v); }\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:4:11]: (style) Condition 'y>255' is always false [knownConditionTrueFalse]\n",
                      errout_str());

        check("typedef unsigned long size_t;\n"
              "int smenu(size_t len, char *str) {\n"
              "    size_t start = 0;\n"
              "    if (len > 1) {\n"
              "        while (start <= len-1 && (str[start]=='{' || str[start]=='}')) start++;\n"
              "        size_t end = len-1;\n"
              "        if (end > 0) return 1;\n"
              "    }\n"
              "    return 0;\n"
              "}\n", settingsUnix64, false);
        ASSERT_EQUALS("[test.c:4:13] -> [test.c:7:17]: (style) Condition 'end>0' is always true [knownConditionTrueFalse]\n", errout_str());
        check("typedef unsigned long size_t;\n"
              "int smenu32(size_t len, char *str) {\n"
              "    size_t start = 0;\n"
              "    if (len > 1) {\n"
              "        while (start <= len-1 && (str[start]=='{' || str[start]=='}')) start++;\n"
              "        size_t end = len-1;\n"
              "        if (end > 0) return 1;\n"
              "    }\n"
              "    return 0;\n"
              "}\n", settingsUnix32, false);
        ASSERT_EQUALS("[test.c:4:13] -> [test.c:7:17]: (style) Condition 'end>0' is always true [knownConditionTrueFalse]\n", errout_str());

        check("typedef unsigned long size_t;\n"
              "int no_loop(size_t len) {\n"
              "    if (len > 1) {\n"
              "        size_t end = len-1;\n"
              "        if (end > 0) return 1;\n"
              "    }\n"
              "    return 0;\n"
              "}\n", settingsUnix64, false);
        ASSERT_EQUALS("[test.c:3:13] -> [test.c:5:17]: (style) Condition 'end>0' is always true [knownConditionTrueFalse]\n", errout_str());

        check("typedef unsigned long size_t;\n"
              "int narrow_size() {\n"
              "    size_t len = 4294967297ULL;\n"
              "    unsigned int end = (unsigned int)(len-1);\n"
              "    if (end > 0) return 1;\n"
              "    return 0;\n"
              "}\n", settingsUnix64, false);
        ASSERT_EQUALS("[test.c:5:13]: (style) Condition 'end>0' is always false [knownConditionTrueFalse]\n", errout_str());

        check("void f(const char* text) {\n"
              "    size_t len = strlen(text) + 1;\n"
              "    if (len > 0) {}\n"
              "}\n", settingsUnix64Std, false);
        ASSERT_EQUALS("[test.c:3:13]: (style) Condition 'len>0' is always true [knownConditionTrueFalse]\n", errout_str());

        check("void f(unsigned x, unsigned k) { if (x * k + 1U == 0U) {} }\n", settingsUnix64);
        ASSERT_EQUALS("", errout_str());

        check("void known_unsigned_point_wrap() {\n"
              "    if (0u - 1u == 4294967295U) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:2:17]: (style) Condition '0u-1u==4294967295U' is always true [knownConditionTrueFalse]\n", errout_str());

        // The dividend of a modulo is bounded by its divisor, so the addition cannot wrap
        check("typedef unsigned long long u64;\n"
              "int rand(void);\n"
              "u64 get_random_uint(u64 max_int) {\n"
              "    return rand() % max_int + 1;\n"
              "}\n"
              "void f(void) {\n"
              "    const u64 max_int = get_random_uint(1000);\n"
              "    if (max_int != 0) {}\n"
              "}\n");
        ASSERT_EQUALS("[test.cpp:8:17]: (style) Condition 'max_int!=0' is always true [knownConditionTrueFalse]\n", errout_str());
        check("unsigned long divisor_unbounded(unsigned long a, unsigned long m) {\n"
              "    if (a % m + 1 == 0) {}\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:2:19]: (style) Condition 'a%m+1==0' is always false [knownConditionTrueFalse]\n", errout_str());

        // A mask and a shift bound their unsigned result like a modulo bounds its dividend
        check("void use(int);\n"
              "void bit_and(unsigned x) {\n"
              "    if ((x & 0xFF) + 1u == 0u) use(1);\n"
              "}\n"
              "void bit_and_symbolic(unsigned x) {\n"
              "    unsigned y = x & 0xFF;\n"
              "    if (y + 1u == 0u) use(2);\n"
              "}\n"
              "void bit_shift(unsigned x) {\n"
              "    if ((x >> 24) + 1u == 0u) use(4);\n"
              "}\n"
              "void bit_shift_unknown(unsigned x, unsigned k) {\n"
              "    if ((x >> k) + 1u == 0u) use(5);\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:3:25]: (style) Condition '(x&0xFF)+1u==0u' is always false [knownConditionTrueFalse]\n"
                      "[test.cpp:7:16]: (style) Condition 'y+1u==0u' is always false [knownConditionTrueFalse]\n"
                      "[test.cpp:10:24]: (style) Condition '(x>>24)+1u==0u' is always false [knownConditionTrueFalse]\n",
                      errout_str());

        // An explicit cast to a wider unsigned type carries only that type's bounds, so the result of
        // '(uint32_t)x' for a 'uint16_t x' would look able to reach 0xFFFFFFFF and the addition would
        // appear to wrap. The operand's own range fits the target type, so the cast cannot leave it.
        check("void use(int);\n"
              "void cast_wrap_check(unsigned short x) {\n"
              "    if ((unsigned int)x + 1u == 0u) use(5);\n"
              "}\n"
              "void cast_assigned(unsigned short x) {\n"
              "    unsigned int y = (unsigned int)x + 0xFFFF0000u;\n"
              "    if (y < 0xFFFF0000u) use(1);\n"
              "}\n"
              "void cast_assigned_narrow(unsigned char x) {\n"
              "    unsigned int y = (unsigned int)x + 0xFFFFFF00u;\n"
              "    if (y < 0xFFFFFF00u) use(3);\n"
              "}\n"
              "void cast_wide_operand(unsigned int x) {\n"
              "    if ((unsigned long long)x + 1u == 0u) use(6);\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:3:30]: (style) Condition '(unsigned int)x+1u==0u' is always false [knownConditionTrueFalse]\n"
                      "[test.cpp:7:11]: (style) Condition 'y<0xFFFF0000u' is always false [knownConditionTrueFalse]\n"
                      "[test.cpp:11:11]: (style) Condition 'y<0xFFFFFF00u' is always false [knownConditionTrueFalse]\n"
                      "[test.cpp:14:36]: (style) Condition '(unsigned long long)x+1u==0u' is always false [knownConditionTrueFalse]\n",
                      errout_str());

        // A wrap check through an assigned variable is a wrap check too: for a == UINT_MAX, 'b' is 0,
        // so 'b == 0' is reachable and must not be reported. The relational form keeps the historical
        // assumption, because it is what reports 'len > 0' for 'len = strlen(text) + 1'.
        check("void use(int);\n"
              "void assigned_wrap(unsigned a) {\n"
              "    unsigned b = a + 1;\n"
              "    if (b == 0) use(7);\n"
              "}\n"
              "void assigned_wrap_ne(unsigned a) {\n"
              "    unsigned b = a + 1;\n"
              "    if (b != 0) use(8);\n"
              "}\n"
              "void assigned_no_wrap_check(unsigned a) {\n"
              "    unsigned b = a + 1;\n"
              "    if (b > 0) use(9);\n"
              "}\n", settingsUnix64);
        ASSERT_EQUALS("[test.cpp:12:11]: (style) Condition 'b>0' is always true [knownConditionTrueFalse]\n",
                      errout_str());
    }
};

REGISTER_TEST(TestCondition)
