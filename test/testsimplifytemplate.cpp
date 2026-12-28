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

#include "errortypes.h"
#include "fixture.h"
#include "helpers.h"
#include "settings.h"
#include "standards.h"
#include "symboldatabase.h"
#include "templatesimplifier.h"
#include "token.h"
#include "tokenize.h"
#include "tokenlist.h"

#include <algorithm>
#include <cstring>
#include <iterator>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

class ErrorLogger;

// the settings with --template-full-rebuild: the symbol database etc. are recreated
// after each template type deduction round instead of being updated incrementally
static Settings makeFullRebuildSettings(const Settings& base)
{
    Settings s = base;
    s.templateFullRebuild = true;
    return s;
}

class TestSimplifyTemplate : public TestFixture {
public:
    TestSimplifyTemplate() : TestFixture("TestSimplifyTemplate") {}

private:
    const Settings settings = settingsBuilder().severity(Severity::portability).build();
    const Settings settings1 = settingsBuilder(settings).library("std.cfg").build();
    const Settings settings1_d = settingsBuilder(settings1).debugwarnings().build();
    const Settings settings1_fr = makeFullRebuildSettings(settings1);

    void run() override {
        TEST_CASE(template1);
        TEST_CASE(template2);
        TEST_CASE(template3);
        TEST_CASE(template4);
        TEST_CASE(template5);
        TEST_CASE(template6);
        TEST_CASE(template7);
        TEST_CASE(template8);
        TEST_CASE(template9);
        TEST_CASE(template10);
        TEST_CASE(template11);
        TEST_CASE(template12);
        TEST_CASE(template13);
        TEST_CASE(template14);
        TEST_CASE(template15);  // recursive templates
        TEST_CASE(template16);
        TEST_CASE(template17);
        TEST_CASE(template18);
        TEST_CASE(template19);
        TEST_CASE(template20);
        TEST_CASE(template21);
        TEST_CASE(template22);
        TEST_CASE(template23);
        TEST_CASE(template24);  // #2648 - using sizeof in template parameter
        TEST_CASE(template25);  // #2648 - another test for sizeof template parameter
        TEST_CASE(template26);  // #2721 - passing 'char[2]' as template parameter
        TEST_CASE(template27);  // #3350 - removing unused template in macro call
        TEST_CASE(template28);
        TEST_CASE(template30);  // #3529 - template < template < ..
        TEST_CASE(template31);  // #4010 - reference type
        TEST_CASE(template32);  // #3818 - mismatching template not handled well
        TEST_CASE(template33);  // #3818,#4544 - inner templates in template instantiation not handled well
        TEST_CASE(template34);  // #3706 - namespace => hang
        TEST_CASE(template35);  // #4074 - A<'x'> a;
        TEST_CASE(template36);  // #4310 - passing unknown template instantiation as template argument
        TEST_CASE(template37);  // #4544 - A<class B> a;
        TEST_CASE(template38);  // #4832 - crash on C++11 right angle brackets
        TEST_CASE(template39);  // #4742 - freeze
        TEST_CASE(template40);  // #5055 - template specialization outside struct
        TEST_CASE(template41);  // #4710 - const in instantiation not handled perfectly
        TEST_CASE(template42);  // #4878 - variadic templates
        TEST_CASE(template43);  // #5097 - assert due to '>>' not treated as end of template instantiation
        TEST_CASE(template44);  // #5297 - TemplateSimplifier::simplifyCalculations not eager enough
        TEST_CASE(template45);  // #5814 - syntax error reported for valid code
        TEST_CASE(template46);  // #5816 - syntax error reported for valid code
        TEST_CASE(template47);  // #6023 - syntax error reported for valid code
        TEST_CASE(template48);  // #6134 - 100% CPU upon invalid code
        TEST_CASE(template49);  // #6237 - template instantiation
        TEST_CASE(template50);  // #4272 - simple partial specialization
        TEST_CASE(template52);  // #6437 - crash upon valid code
        TEST_CASE(template53);  // #4335 - bail out for valid code
        TEST_CASE(template54);  // #6587 - memory corruption upon valid code
        TEST_CASE(template55);  // #6604 - simplify "const const" to "const" in template instantiations
        TEST_CASE(template56);  // #7117 - const ternary operator simplification as template parameter
        TEST_CASE(template57);  // #7891
        TEST_CASE(template58);  // #6021 - use after free (deleted tokens in simplifyCalculations)
        TEST_CASE(template59);  // #8051 - TemplateSimplifier::simplifyTemplateInstantiation failure
        TEST_CASE(template60);  // handling of methods outside template definition
        TEST_CASE(template61);  // daca2, kodi
        TEST_CASE(template62);  // #8314 - inner template instantiation
        TEST_CASE(template63);  // #8576 - qualified type
        TEST_CASE(template64);  // #8683
        TEST_CASE(template65);  // #8321
        TEST_CASE(template66);  // #8725
        TEST_CASE(template67);  // #8122
        TEST_CASE(template68);  // union
        TEST_CASE(template69);  // #8791
        TEST_CASE(template70);  // #5289
        TEST_CASE(template71);  // #8821
        TEST_CASE(template72);
        TEST_CASE(template73);
        TEST_CASE(template74);
        TEST_CASE(template75);
        TEST_CASE(template76);
        TEST_CASE(template77);
        TEST_CASE(template78);
        TEST_CASE(template79); // #5133
        TEST_CASE(template80);
        TEST_CASE(template81);
        TEST_CASE(template82); // #8603
        TEST_CASE(template83); // #8867
        TEST_CASE(template84); // #8880
        TEST_CASE(template85); // #8902 crash
        TEST_CASE(template86); // crash
        TEST_CASE(template87);
        TEST_CASE(template88); // #6183
        TEST_CASE(template89); // #8917
        TEST_CASE(template90); // crash
        TEST_CASE(template91);
        TEST_CASE(template92);
        TEST_CASE(template93); // crash
        TEST_CASE(template94); // #8927 crash
        TEST_CASE(template95); // #7417
        TEST_CASE(template96); // #7854
        TEST_CASE(template97);
        TEST_CASE(template98); // #8959
        TEST_CASE(template99); // #8960
        TEST_CASE(template100); // #8967
        TEST_CASE(template101); // #8968
        TEST_CASE(template102); // #9005
        TEST_CASE(template103);
        TEST_CASE(template104); // #9021
        TEST_CASE(template105); // #9076
        TEST_CASE(template106);
        TEST_CASE(template107); // #8663
        TEST_CASE(template108); // #9109
        TEST_CASE(template109); // #9144
        TEST_CASE(template110);
        TEST_CASE(template111); // crash
        TEST_CASE(template112); // #9146 syntax error
        TEST_CASE(template113);
        TEST_CASE(template114); // #9155
        TEST_CASE(template115); // #9153
        TEST_CASE(template116); // #9178
        TEST_CASE(template117);
        TEST_CASE(template118);
        TEST_CASE(template119); // #9186
        TEST_CASE(template120);
        TEST_CASE(template121); // #9193
        TEST_CASE(template122); // #9147
        TEST_CASE(template123); // #9183
        TEST_CASE(template124); // #9197
        TEST_CASE(template125);
        TEST_CASE(template126); // #9217
        TEST_CASE(template127); // #9225
        TEST_CASE(template128); // #9224
        TEST_CASE(template129);
        TEST_CASE(template130); // #9246
        TEST_CASE(template131); // #9249
        TEST_CASE(template132); // #9250
        TEST_CASE(template133);
        TEST_CASE(template134);
        TEST_CASE(template135);
        TEST_CASE(template136); // #9287
        TEST_CASE(template137); // #9288
        TEST_CASE(template138);
        TEST_CASE(template139);
        TEST_CASE(template140);
        TEST_CASE(template141); // #9337
        TEST_CASE(template142); // #9338
        TEST_CASE(template143);
        TEST_CASE(template144); // #9046
        TEST_CASE(template145); // syntax error
        TEST_CASE(template146); // syntax error
        TEST_CASE(template147); // syntax error
        TEST_CASE(template148); // syntax error
        TEST_CASE(template149); // unknown macro
        TEST_CASE(template150); // syntax error
        TEST_CASE(template151); // crash
        TEST_CASE(template152); // #9467
        TEST_CASE(template153); // #9483
        TEST_CASE(template154); // #9495
        TEST_CASE(template155); // #9539
        TEST_CASE(template156);
        TEST_CASE(template157); // #9854
        TEST_CASE(template158); // daca crash
        TEST_CASE(template159); // #9886
        TEST_CASE(template160);
        TEST_CASE(template161);
        TEST_CASE(template162);
        TEST_CASE(template163); // #9685 syntax error
        TEST_CASE(template164); // #9394
        TEST_CASE(template165); // #10032 syntax error
        TEST_CASE(template166); // #10081 hang
        TEST_CASE(template167);
        TEST_CASE(template168);
        TEST_CASE(template169);
        TEST_CASE(template170); // crash
        TEST_CASE(template171); // crash
        TEST_CASE(template172); // #10258 crash
        TEST_CASE(template173); // #10332 crash
        TEST_CASE(template174); // #10506 hang
        TEST_CASE(template175); // #10908
        TEST_CASE(template176); // #11146
        TEST_CASE(template177);
        TEST_CASE(template178);
        TEST_CASE(template179);
        TEST_CASE(template180);
        TEST_CASE(template181);
        TEST_CASE(template182); // #13770
        TEST_CASE(template183);
        TEST_CASE(template184);
        TEST_CASE(template185); // braces with a comma in a template argument
        TEST_CASE(template186); // comparisons and ?: that look like template arguments
        TEST_CASE(template187); // '>' and ',' inside braces in a template argument
        TEST_CASE(template188); // ?: with a comparison as condition inside braces
        TEST_CASE(template_specialization_1);  // #7868 - template specialization template <typename T> struct S<C<T>> {..};
        TEST_CASE(template_specialization_2);  // #7868 - template specialization template <typename T> struct S<C<T>> {..};
        TEST_CASE(template_specialization_3);
        TEST_CASE(template_enum);  // #6299 Syntax error in complex enum declaration (including template)
        TEST_CASE(template_unhandled);
        TEST_CASE(template_default_parameter);
        TEST_CASE(template_forward_declared_default_parameter);
        TEST_CASE(template_default_type);
        TEST_CASE(template_typename);
        TEST_CASE(template_constructor);    // #3152 - template constructor is removed
        TEST_CASE(syntax_error_templates_1);
        TEST_CASE(template_member_ptr); // Ticket #5786 - crash upon valid code
        TEST_CASE(template_namespace_1);
        TEST_CASE(template_namespace_2);
        TEST_CASE(template_namespace_3);
        TEST_CASE(template_namespace_4);
        TEST_CASE(template_namespace_5);
        TEST_CASE(template_namespace_6);
        TEST_CASE(template_namespace_7); // #8768
        TEST_CASE(template_namespace_8);
        TEST_CASE(template_namespace_9);
        TEST_CASE(template_namespace_10);
        TEST_CASE(template_namespace_11); // #7145
        TEST_CASE(template_namespace_12);
        TEST_CASE(template_namespace_13);
        TEST_CASE(template_pointer_type);
        TEST_CASE(template_array_type);

        // Test TemplateSimplifier::templateParameters
        TEST_CASE(templateParameters);

        TEST_CASE(templateNamePosition);

        TEST_CASE(findTemplateDeclarationEnd);

        TEST_CASE(getTemplateParametersInDeclaration);

        TEST_CASE(expandSpecialized1);
        TEST_CASE(expandSpecialized2);
        TEST_CASE(expandSpecialized3); // #8671
        TEST_CASE(expandSpecialized4);
        TEST_CASE(expandSpecialized5); // #10494

        TEST_CASE(templateAlias1);
        TEST_CASE(templateAlias2);
        TEST_CASE(templateAlias3); // #8315
        TEST_CASE(templateAlias4); // #9070
        TEST_CASE(templateAlias5);

        // Test TemplateSimplifier::instantiateMatch
        TEST_CASE(instantiateMatchTest);
        TEST_CASE(templateParameterWithoutName); // #8602 Template default parameter without name yields syntax error

        TEST_CASE(templateTypeDeduction1); // #8962
        TEST_CASE(templateTypeDeduction2);
        TEST_CASE(templateTypeDeduction3);
        TEST_CASE(templateTypeDeduction4); // #9983
        TEST_CASE(templateTypeDeduction5);
        TEST_CASE(templateTypeDeduction6); // deduction from variables
        TEST_CASE(templateTypeDeduction7); // parameter forms: T, T&, const T&, T*
        TEST_CASE(templateTypeDeduction8); // deduction from expressions
        TEST_CASE(templateTypeDeduction9); // multiple parameters, scopes, bailouts
        TEST_CASE(templateTypeDeduction10);          // parameter visibility: init list, const method
        TEST_CASE(templateTypeDeduction11);          // unqualified lookup: enclosing scopes, shadowing
        TEST_CASE(templateTypeDeduction12);          // base class member templates, out of class method bodies
        TEST_CASE(templateTypeDeduction13);          // members declared after the member function are visible
        TEST_CASE(templateTypeDeduction14);          // a non template overload might be a better match
        TEST_CASE(templateTypeDeduction15);          // final classes
        TEST_CASE(templateTypeDeduction16);          // template between two blocks of the same namespace
        TEST_CASE(templateTypeDeductionTokenTypes);  // standard types/keywords keep their token type
        TEST_CASE(templateTypeDeductionVarIds);      // several instantiations in one round get separate variable ids
        TEST_CASE(templateTypeDeductionAccess);      // instantiated member templates get the access specifier in force
        TEST_CASE(templateTypeDeductionRedeclared);  // twice declared template: the surviving declaration stays valid
        TEST_CASE(templateTypeDeductionFullRebuild); // --template-full-rebuild gives the same result
        TEST_CASE(templateTypeDeductionMultiPass);   // a pending deduction survives later simplifier passes
        TEST_CASE(templateTypeDeductionNested);      // calls inside a body created by deduction are deduced too
        TEST_CASE(templateTypeDeductionOutOfLine);   // member template defined out of line, class in a namespace
        TEST_CASE(templateTypeDeductionShadowedType); // the deduced type name means another type in the template's scope
        TEST_CASE(templateTypeDeductionRecursion);   // recursive calls are deduced, not renamed to the current instantiation
        TEST_CASE(templateTypeDeductionRecursiveInstantiation); // #15372
        TEST_CASE(templateTypeDeductionMutualRecursion); // #15372
        TEST_CASE(templateTypeDeductionRemainingCalls); // the generic definition stays while undeduced calls remain
        TEST_CASE(templateTypeDeductionClassMembers);  // out of line members of a class template are not kept for pending deductions
        TEST_CASE(templateTypeDeductionEnum);        // enum arguments deduce the enum, not its underlying type
        TEST_CASE(templateTypeDeductionArray);       // array arguments: only the decayed dimension is a pointer
        TEST_CASE(templateTypeDeductionConstPointer); // "const T *": the parameter provides the pointee const
        TEST_CASE(templateTypeDeductionFunctionPointer); // pointers to functions and to members are not deduced
        TEST_CASE(templateTypeDeductionPointerToArray); // a pointer to an array is not a pointer to a pointer
        TEST_CASE(templateTypeDeductionMemberCall);  // "obj . f ( x )": lookup in the class of the object, not at the call site

        TEST_CASE(simplifyTemplateArgs1);
        TEST_CASE(simplifyTemplateArgs2);
        TEST_CASE(simplifyTemplateArgs3);
        TEST_CASE(simplifyTemplateArgsInvalidCharLiteral);

        TEST_CASE(template_variadic_1); // #9144
        TEST_CASE(template_variadic_2); // #4349
        TEST_CASE(template_variadic_3); // #6172
        TEST_CASE(template_variadic_4);

        TEST_CASE(template_variable_1);
        TEST_CASE(template_variable_2);
        TEST_CASE(template_variable_3);
        TEST_CASE(template_variable_4);

        TEST_CASE(simplifyDecltype);

        TEST_CASE(castInExpansion);

        TEST_CASE(fold_expression_1);
        TEST_CASE(fold_expression_2);
        TEST_CASE(fold_expression_3);
        TEST_CASE(fold_expression_4);

        TEST_CASE(concepts1);
        TEST_CASE(requires1);
        TEST_CASE(requires2);
        TEST_CASE(requires3);
        TEST_CASE(requires4);
        TEST_CASE(requires5);
        TEST_CASE(requires6);

        TEST_CASE(explicitBool1);
        TEST_CASE(explicitBool2);

        TEST_CASE(templateArgPreserveType); // #13882 - type of template argument

        TEST_CASE(template_shift_negative); // shift folding with a negative operand

        TEST_CASE(dumpTemplateArgFrom);
    }

    class TemplateSimplifierTest final : public TemplateSimplifier
    {
        friend class TestSimplifyTemplate;
    };

    class TokenizerTest final : public Tokenizer
    {
        friend class TestSimplifyTemplate;
    public:
        TokenizerTest(TokenList tokenList, ErrorLogger &errorLogger)
            : Tokenizer(std::move(tokenList), errorLogger)
        {}
    };

    struct CheckOptions
    {
        bool debugwarnings = false;
        bool templateFullRebuild = false;
    };

    const Settings& checkOptionsSettings(const CheckOptions& options) const
    {
        if (options.templateFullRebuild)
            return settings1_fr;
        return options.debugwarnings ? settings1_d : settings1;
    }

#define tok(...) tok_(__FILE__, __LINE__, __VA_ARGS__)
    template<size_t size>
    std::string tok_(const char* file, int line, const char (&code)[size], const CheckOptions& options = make_default_obj(), bool varid = false) {
        const Settings& s = checkOptionsSettings(options);
        SimpleTokenizer tokenizer(s, *this);

        ASSERT_LOC(tokenizer.tokenize(code), file, line);

        if (!varid)
            return tokenizer.tokens()->stringifyList(nullptr, true);
        Token::stringifyOptions str_options = Token::stringifyOptions::forDebugVarId();
        str_options.files = false;
        str_options.linenumbers = false;
        str_options.linebreaks = false;
        return tokenizer.tokens()->stringifyList(str_options);
    }

    // tok() with the variable ids in the output
#define tokVarId(...) tokVarId_(__FILE__, __LINE__, __VA_ARGS__)
    template<size_t size>
    std::string tokVarId_(const char* file,
                          int line,
                          const char (&code)[size],
                          const CheckOptions& options = make_default_obj())
    {
        return tok_(file, line, code, options, /*varid*/ true);
    }

    // the function with the given name that is declared in the scope with the given
    // name, nullptr when there is none. Instantiated templates are named with spaces
    // ("f < int >").
    static const Function* findFunctionInScope(const Tokenizer& tokenizer,
                                               const std::string& scopeName,
                                               const std::string& functionName)
    {
        const Scope* scope = tokenizer.getSymbolDatabase()->findScopeByName(scopeName);
        if (!scope)
            return nullptr;
        const auto it = std::find_if(scope->functionList.cbegin(), scope->functionList.cend(), [&](const Function& function) {
            return function.name() == functionName;
        });
        return it == scope->functionList.cend() ? nullptr : &*it;
    }

    // is the token in the token list of the tokenizer?
    static bool isLiveToken(const Tokenizer& tokenizer, const Token* tok)
    {
        for (const Token* tok2 = tokenizer.tokens(); tok2; tok2 = tok2->next()) {
            if (tok2 == tok)
                return true;
        }
        return false;
    }

#define dump(...) dump_(__FILE__, __LINE__, __VA_ARGS__)
    template<size_t size>
    std::string dump_(const char* file, int line, const char (&code)[size], const CheckOptions& options = make_default_obj()) {
        const Settings& s = options.debugwarnings ? settings1_d : settings1;
        SimpleTokenizer tokenizer(s, *this);

        ASSERT_LOC(tokenizer.tokenize(code), file, line);

        std::ostringstream ostr;
        (tokenizer.dump)(ostr);

        return ostr.str();
    }

    void template1() {
        const char code[] = "template <class T> T f(T val) { T a; }\n"
                            "f<int>(10);\n";

        const char expected[] = "int f<int> ( int val ) ; "
                                "f<int> ( 10 ) ; "
                                "int f<int> ( int val ) { int a ; }";

        ASSERT_EQUALS(expected, tok(code));
    }

    void template2() {
        const char code[] = "template <class T> class Fred { T a; };\n"
                            "Fred<int> fred;\n";

        const char expected[] = "class Fred<int> ; "
                                "Fred<int> fred ; "
                                "class Fred<int> { int a ; } ;";

        ASSERT_EQUALS(expected, tok(code));
    }

    void template3() {
        const char code[] = "template <class T, int sz> class Fred { T data[sz]; };\n"
                            "Fred<float,4> fred;\n";

        const char expected[] = "class Fred<float,4> ; "
                                "Fred<float,4> fred ; "
                                "class Fred<float,4> { float data [ 4 ] ; } ;";

        ASSERT_EQUALS(expected, tok(code));
    }

    void template4() {
        const char code[] = "template <class T> class Fred { Fred(); };\n"
                            "Fred<float> fred;\n";

        const char expected[] = "class Fred<float> ; "
                                "Fred<float> fred ; "
                                "class Fred<float> { Fred<float> ( ) ; } ;";

        ASSERT_EQUALS(expected, tok(code));
    }

    void template5() {
        const char code[] = "template <class T> class Fred { };\n"
                            "template <class T> Fred<T>::Fred() { }\n"
                            "Fred<float> fred;\n";

        const char expected[] = "class Fred<float> ; "
                                "Fred<float> fred ; "
                                "class Fred<float> { } ; "
                                "Fred<float> :: Fred<float> ( ) { }";

        ASSERT_EQUALS(expected, tok(code));
    }

    void template6() {
        const char code[] = "template <class T> class Fred { };\n"
                            "Fred<float> fred1;\n"
                            "Fred<float> fred2;\n";

        const char expected[] = "class Fred<float> ; "
                                "Fred<float> fred1 ; "
                                "Fred<float> fred2 ; "
                                "class Fred<float> { } ;";

        ASSERT_EQUALS(expected, tok(code));
    }

    void template7() {
        // A template class that is not used => no simplification
        {
            const char code[] = "template <class T>\n"
                                "class ABC\n"
                                "{\n"
                                "public:\n"
                                "    typedef ABC<T> m;\n"
                                "};\n";

            const char expected[] = "template < class T > class ABC { public: } ;";

            ASSERT_EQUALS(expected, tok(code));
        }

        {
            const char code[] = "template <typename T> class ABC {\n"
                                "public:\n"
                                "    typedef std::vector<T> type;\n"
                                "};\n"
                                "int main() {\n"
                                "    ABC<int>::type v;\n"
                                "    v.push_back(4);\n"
                                "    return 0;\n"
                                "}\n";

            const char wanted[] = "class ABC<int> ; "
                                  "int main ( ) { "
                                  "std :: vector < int > v ; "
                                  "v . push_back ( 4 ) ; "
                                  "return 0 ; "
                                  "} "
                                  "class ABC<int> { public: } ;";

            const char current[] = "class ABC<int> ; "
                                   "int main ( ) { "
                                   "ABC<int> :: type v ; "
                                   "v . push_back ( 4 ) ; "
                                   "return 0 ; "
                                   "} "
                                   "class ABC<int> { public: } ;";

            TODO_ASSERT_EQUALS(wanted, current, tok(code));
        }

        {
            const char code[] = "template <typename T> class ABC {\n"
                                "public:\n"
                                "    typedef std::vector<T> type;\n"
                                "    void f()\n"
                                "    {\n"
                                "      ABC<int>::type v;\n"
                                "      v.push_back(4);\n"
                                "    }\n"
                                "};\n";

            const char expected[] = "template < typename T > class ABC { "
                                    "public: void f ( ) { "
                                    "ABC < int > :: type v ; "
                                    "v . push_back ( 4 ) ; "
                                    "} "
                                    "} ;";

            ASSERT_EQUALS(expected, tok(code));
        }
    }

    // Template definitions but no usage => no expansion
    void template8() {
        const char code[] = "template<typename T> class A;\n"
                            "template<typename T> class B;\n"
                            "\n"
                            "typedef A<int> x;\n"
                            "typedef B<int> y;\n"
                            "\n"
                            "template<typename T> class A {\n"
                            "    void f() {\n"
                            "        B<T> a = B<T>::g();\n"
                            "        T b = 0;\n"
                            "        if (b)\n"
                            "            b = 0;\n"
                            "    }\n"
                            "};\n"
                            "\n"
                            "template<typename T> inline B<T> h() { return B<T>(); }\n";

        ASSERT_EQUALS("template < typename T > class A ; "
                      "template < typename T > class B ; "
                      "template < typename T > class A { void f ( ) { B < T > a ; a = B < T > :: g ( ) ; T b ; b = 0 ; if ( b ) { b = 0 ; } } } ; "
                      "template < typename T > B < T > h ( ) { return B < T > ( ) ; }", tok(code));

        ASSERT_EQUALS("class A { template < typename T > int foo ( T d ) ; } ;", tok("class A{ template<typename T> int foo(T d);};\n"));
    }

    void template9() {
        const char code[] = "template < typename T > class A { } ;\n"
                            "\n"
                            "void f ( ) {\n"
                            "    A < int > a ;\n"
                            "}\n"
                            "\n"
                            "template < typename T >\n"
                            "class B {\n"
                            "    void g ( ) {\n"
                            "        A < T > b = A < T > :: h ( ) ;\n"
                            "    }\n"
                            "} ;\n";

        // The expected result..
        const char expected[] = "class A<int> ; "
                                "void f ( ) { A<int> a ; } "
                                "template < typename T > class B { void g ( ) { A < T > b ; b = A < T > :: h ( ) ; } } ; "
                                "class A<int> { } ;";

        ASSERT_EQUALS(expected, tok(code));
    }

    void template10() {
        const char code[] = "template <int ui, typename T> T * foo()\n"
                            "{ return new T[ui]; }\n"
                            "\n"
                            "void f ( )\n"
                            "{\n"
                            "    foo<3,int>();\n"
                            "}\n";

        // The expected result..
        const char expected[] = "int * foo<3,int> ( ) ; "
                                "void f ( ) "
                                "{"
                                " foo<3,int> ( ) ; "
                                "} "
                                "int * foo<3,int> ( ) { return new int [ 3 ] ; }";
        ASSERT_EQUALS(expected, tok(code));
    }

    void template11() {
        const char code[] = "template <int ui, typename T> T * foo()\n"
                            "{ return new T[ui]; }\n"
                            "\n"
                            "void f ( )\n"
                            "{\n"
                            "    char * p = foo<3,char>();\n"
                            "}\n";

        // The expected result..
        const char expected[] = "char * foo<3,char> ( ) ; "
                                "void f ( ) "
                                "{"
                                " char * p ; p = foo<3,char> ( ) ; "
                                "} "
                                "char * foo<3,char> ( ) { return new char [ 3 ] ; }";
        ASSERT_EQUALS(expected, tok(code));
    }

    void template12() {
        const char code[] = "template <int x, int y, int z>\n"
                            "class A : public B<x, y, (x - y) ? ((y < z) ? 1 : -1) : 0>\n"
                            "{ };\n"
                            "\n"
                            "void f()\n"
                            "{\n"
                            "    A<12,12,11> a;\n"
                            "}\n";
        const char expected[] = "class A<12,12,11> ; "
                                "void f ( ) "
                                "{"
                                " A<12,12,11> a ; "
                                "} "
                                "class A<12,12,11> : public B < 12 , 12 , 0 > "
                                "{ } ;";
        ASSERT_EQUALS(expected, tok(code));
    }

    void template13() {
        const char code[] = "class BB {};\n"
                            "\n"
                            "template <class T>\n"
                            "class AA {\n"
                            "public:\n"
                            "    static AA<T> create(T* newObject);\n"
                            "    static int size();\n"
                            "};\n"
                            "\n"
                            "class CC { public: CC(AA<BB>, int) {} };\n"
                            "\n"
                            "class XX {\n"
                            "    AA<CC> y;\n"
                            "public:\n"
                            "    XX();\n"
                            "};\n"
                            "\n"
                            "XX::XX():\n"
                            "    y(AA<CC>::create(new CC(AA<BB>(), 0)))\n"
                            "    {}\n"
                            "\n"
                            "int yy[AA<CC>::size()];\n";
        const char expected[] = "class BB { } ; "
                                "class AA<BB> ; "
                                "class AA<CC> ; "
                                "class CC { public: CC ( AA<BB> , int ) { } } ; "
                                "class XX { "
                                "AA<CC> y ; "
                                "public: "
                                "XX ( ) ; "
                                "} ; "
                                "XX :: XX ( ) : "
                                "y ( AA<CC> :: create ( new CC ( AA<BB> ( ) , 0 ) ) ) "
                                "{ } "
                                "int yy [ AA<CC> :: size ( ) ] ; "
                                "class AA<BB> { "
                                "public: "
                                "static AA<BB> create ( BB * newObject ) ; "
                                "static int size ( ) ; "
                                "} ; "
                                "class AA<CC> { "
                                "public: "
                                "static AA<CC> create ( CC * newObject ) ; "
                                "static int size ( ) ; "
                                "} ;";
        ASSERT_EQUALS(expected, tok(code));
    }

    void template14() {
        const char code[] = "template <> void foo<int *>()\n"
                            "{ x(); }\n"
                            "\n"
                            "int main()\n"
                            "{\n"
                            "foo<int*>();\n"
                            "}\n";
        const char expected[] = "void foo<int*> ( ) ; "
                                "void foo<int*> ( ) "
                                "{ x ( ) ; } "
                                "int main ( ) "
                                "{ foo<int*> ( ) ; }";
        ASSERT_EQUALS(expected, tok(code));
    }

    void template15() { // recursive templates  #3130 etc
        const char code[] = "template <unsigned int i> void a()\n"
                            "{\n"
                            "    a<i-1>();\n"
                            "}\n"
                            "\n"
                            "template <> void a<0>()\n"
                            "{ }\n"
                            "\n"
                            "int main()\n"
                            "{\n"
                            "    a<2>();\n"
                            "    return 0;\n"
                            "}\n";

        // The expected result..
        const char expected[] = "void a<0> ( ) ; "
                                "void a<2> ( ) ; "
                                "void a<1> ( ) ; "
                                "void a<0> ( ) { } "
                                "int main ( ) "
                                "{ a<2> ( ) ; return 0 ; } "
                                "void a<2> ( ) { a<1> ( ) ; } "
                                "void a<1> ( ) { a<0> ( ) ; }";

        ASSERT_EQUALS(expected, tok(code));

        // #3130
        const char code2[] = "template <int n> struct vec {\n"
                             "  vec() {}\n"
                             "  vec(const vec<n-1>& v) {}\n" // <- never used don't instantiate
                             "};\n"
                             "\n"
                             "vec<4> v;\n";
        const char expected2[] = "struct vec<4> ; "
                                 "vec<4> v ; "
                                 "struct vec<4> { "
                                 "vec<4> ( ) { } "
                                 "vec<4> ( const vec < ( int ) 4 - 1 > & v ) { } "
                                 "} ;";

        ASSERT_EQUALS(expected2, tok(code2));
    }

    void template16() {
        const char code[] = "template <unsigned int i> void a()\n"
                            "{ }\n"
                            "\n"
                            "template <unsigned int i> void b()\n"
                            "{ a<i>(); }\n"
                            "\n"
                            "int main()\n"
                            "{\n"
                            "    b<2>();\n"
                            "    return 0;\n"
                            "}\n";

        const char expected[] = "void a<2> ( ) ; "
                                "void b<2> ( ) ; "
                                "int main ( ) { b<2> ( ) ; return 0 ; } "
                                "void b<2> ( ) { a<2> ( ) ; } "
                                "void a<2> ( ) { }";

        ASSERT_EQUALS(expected, tok(code));
    }

    void template17() {
        const char code[] = "template<class T>\n"
                            "class Fred\n"
                            "{\n"
                            "    template<class T>\n"
                            "    static shared_ptr< Fred<T> > CreateFred()\n"
                            "    {\n"
                            "    }\n"
                            "};\n"
                            "\n"
                            "shared_ptr<int> i;\n";
        const char expected[] = "template < class T > "
                                "class Fred "
                                "{ "
                                "template < class T > "
                                "static shared_ptr < Fred < T > > CreateFred ( ) "
                                "{ "
                                "} "
                                "} ; "
                                "shared_ptr < int > i ;";
        ASSERT_EQUALS(expected, tok(code));
    }

    void template18() {
        const char code[] = "template <class T> class foo { T a; };\n"
                            "foo<int> *f;\n";

        const char expected[] = "class foo<int> ; "
                                "foo<int> * f ; "
                                "class foo<int> { int a ; } ;";

        ASSERT_EQUALS(expected, tok(code));
    }

    void template19() {
        const char code[] = "template <typename T> T & foo()\n"
                            "{ static T temp; return temp; }\n"
                            "\n"
                            "void f ( )\n"
                            "{\n"
                            "    char p = foo<char>();\n"
                            "}\n";

        // The expected result..
        const char expected[] = "char & foo<char> ( ) ; "
                                "void f ( ) "
                                "{"
                                " char p ; p = foo<char> ( ) ; "
                                "} "
                                "char & foo<char> ( ) { static char temp ; return temp ; }";
        ASSERT_EQUALS(expected, tok(code));
    }

    void template20() {
        // Ticket #1788 - the destructor implementation is lost
        const char code[] = "template <class T> class A { public:  ~A(); };\n"
                            "template <class T> A<T>::~A() {}\n"
                            "A<int> a;\n";

        // The expected result..
        const char expected[] = "class A<int> ; "
                                "A<int> a ; "
                                "class A<int> { public: ~ A<int> ( ) ; } ; "
                                "A<int> :: ~ A<int> ( ) { }";
        ASSERT_EQUALS(expected, tok(code));
    }

    void template21() {
        {
            const char code[] = "template <class T> struct Fred { T a; };\n"
                                "Fred<int> fred;\n";

            const char expected[] = "struct Fred<int> ; "
                                    "Fred<int> fred ; "
                                    "struct Fred<int> { int a ; } ;";

            ASSERT_EQUALS(expected, tok(code));
        }

        {
            const char code[] = "template <class T, int sz> struct Fred { T data[sz]; };\n"
                                "Fred<float,4> fred;\n";

            const char expected[] = "struct Fred<float,4> ; "
                                    "Fred<float,4> fred ; "
                                    "struct Fred<float,4> { float data [ 4 ] ; } ;";

            ASSERT_EQUALS(expected, tok(code));
        }

        {
            const char code[] = "template <class T> struct Fred { Fred(); };\n"
                                "Fred<float> fred;\n";

            const char expected[] = "struct Fred<float> ; "
                                    "Fred<float> fred ; "
                                    "struct Fred<float> { Fred<float> ( ) ; } ;";

            ASSERT_EQUALS(expected, tok(code));
        }

        {
            const char code[] = "template <class T> struct Fred { };\n"
                                "Fred<float> fred1;\n"
                                "Fred<float> fred2;\n";

            const char expected[] = "struct Fred<float> ; "
                                    "Fred<float> fred1 ; "
                                    "Fred<float> fred2 ; "
                                    "struct Fred<float> { } ;";

            ASSERT_EQUALS(expected, tok(code));
        }
    }

    void template22() {
        const char code[] = "template <class T> struct Fred { T a; };\n"
                            "Fred<std::string> fred;\n";

        const char expected[] = "struct Fred<std::string> ; "
                                "Fred<std::string> fred ; "
                                "struct Fred<std::string> { std :: string a ; } ;";

        ASSERT_EQUALS(expected, tok(code));
    }

    void template23() {
        const char code[] = "template <class T> void foo() { }\n"
                            "void bar() {\n"
                            "    std::cout << (foo<double>());\n"
                            "}\n";

        const char expected[] = "void foo<double> ( ) ; "
                                "void bar ( ) {"
                                " std :: cout << ( foo<double> ( ) ) ; "
                                "} "
                                "void foo<double> ( ) { }";

        ASSERT_EQUALS(expected, tok(code));
    }

    void template24() {
        // #2648
        const char code[] = "template<int n> struct B\n"
                            "{\n"
                            "  int a[n];\n"
                            "};\n"
                            "\n"
                            "template<int x> class bitset: B<sizeof(int)>\n"
                            "{};\n"
                            "\n"
                            "bitset<1> z;\n";
        const char expected[] = "struct B<4> ; "
                                "class bitset<1> ; "
                                "bitset<1> z ; "
                                "class bitset<1> : B<4> { } ; "
                                "struct B<4> { int a [ 4 ] ; } ;";
        ASSERT_EQUALS(expected, tok(code));
    }

    void template25() {
        const char code[] = "template<int n> struct B\n"
                            "{\n"
                            "  int a[n];\n"
                            "};\n"
                            "\n"
                            "template<int x> class bitset: B<((sizeof(int)) ? : 1)>\n"
                            "{};\n"
                            "\n"
                            "bitset<1> z;\n";
        const char expected[] = "struct B<4> ; "
                                "class bitset<1> ; "
                                "bitset<1> z ; "
                                "class bitset<1> : B<4> { } ; "
                                "struct B<4> { int a [ 4 ] ; } ;";
        ASSERT_EQUALS(expected, tok(code));
    }

    void template26() {
        // #2721
        const char code[] = "template<class T>\n"
                            "class A { public: T x; };\n"
                            "\n"
                            "template<class M>\n"
                            "class C: public A<char[M]> {};\n"
                            "\n"
                            "C<2> a;\n";
        ASSERT_EQUALS("class A<char[2]> ; class C<2> ; C<2> a ; class C<2> : public A<char[2]> { } ; class A<char[2]> { public: char [ 2 ] x ; } ;", tok(code));
    }

    void template27() {
        // #3350 - template inside macro call
        const char code[] = "X(template<class T> class Fred);\n";
        ASSERT_THROW_INTERNAL(tok(code), SYNTAX);
    }

    void template28() {
        // #3226 - inner template
        const char code[] = "template<class A, class B> class Fred {};\n"
                            "Fred<int,Fred<int,int> > x;\n";
        ASSERT_EQUALS("class Fred<int,int> ; "
                      "class Fred<int,Fred<int,int>> ; "
                      "Fred<int,Fred<int,int>> x ; "
                      "class Fred<int,int> { } ; "
                      "class Fred<int,Fred<int,int>> { } ;", tok(code));
    }

    void template30() {
        // #3529 - template < template < ..
        const char code[] = "template<template<class> class A, class B> void f(){}\n";
        ASSERT_EQUALS("template < template < class > class A , class B > void f ( ) { }", tok(code));
    }

    void template31() {
        // #4010 - template reference type
        const char code[] = "template<class T> struct A{}; A<int&> a;\n";
        ASSERT_EQUALS("struct A<int&> ; "
                      "A<int&> a ; "
                      "struct A<int&> { } ;", tok(code));

        // #7409 - rvalue
        const char code2[] = "template<class T> struct A{}; A<int&&> a;\n";
        ASSERT_EQUALS("struct A<int&&> ; "
                      "A<int&&> a ; "
                      "struct A<int&&> { } ;", tok(code2));
    }

    void template32() {
        // #3818 - mismatching template not handled well
        const char code[] = "template <class T1, class T2, class T3, class T4 > struct A { };\n"
                            "\n"
                            "template <class T>\n"
                            "struct B\n"
                            "{\n"
                            "    public:\n"
                            "        A < int, Pair<T, int>, int > a;\n"  // mismatching parameters => don't instantiate
                            "};\n"
                            "\n"
                            "B<int> b;\n";
        ASSERT_EQUALS("template < class T1 , class T2 , class T3 , class T4 > struct A { } ; "
                      "struct B<int> ; "
                      "B<int> b ; "
                      "struct B<int> { public: A < int , Pair < int , int > , int > a ; } ;", tok(code));
    }

    void template33() {
        {
            // #3818 - inner templates in template instantiation not handled well
            const char code[] = "template<class T> struct A { };\n"
                                "template<class T> struct B { };\n"
                                "template<class T> struct C { A<B<X<T> > > ab; };\n"
                                "C<int> c;\n";
            ASSERT_EQUALS("struct A<B<X<int>>> ; "
                          "struct B<X<int>> ; "
                          "struct C<int> ; "
                          "C<int> c ; "
                          "struct C<int> { A<B<X<int>>> ab ; } ; "
                          "struct B<X<int>> { } ; "  // <- redundant.. but nevermind
                          "struct A<B<X<int>>> { } ;", tok(code));
        }

        {
            // #4544
            const char code[] = "struct A { };\n"
                                "template<class T> struct B { };\n"
                                "template<class T> struct C { };\n"
                                "C< B<A> > c;\n";
            ASSERT_EQUALS("struct A { } ; "
                          "template < class T > struct B { } ; "  // <- redundant.. but nevermind
                          "struct C<B<A>> ; "
                          "C<B<A>> c ; "
                          "struct C<B<A>> { } ;",
                          tok(code));
        }
    }

    void template34() {
        // #3706 - namespace => hang
        const char code[] = "namespace abc {\n"
                            "template <typename T> struct X { void f(X<T> &x) {} };\n"
                            "}\n"
                            "template <> int X<int>::Y(0);\n";
        (void)tok(code);
    }

    void template35() { // #4074 - "A<'x'> a;" is not recognized as template instantiation
        const char code[] = "template <char c> class A {};\n"
                            "A <'x'> a;\n";
        ASSERT_EQUALS("class A<'x'> ; "
                      "A<'x'> a ; "
                      "class A<'x'> { } ;", tok(code));
    }

    void template36() { // #4310 - Passing unknown template instantiation as template argument
        const char code[] = "template <class T> struct X { T t; };\n"
                            "template <class C> struct Y { Foo < X< Bar<C> > > _foo; };\n" // <- Bar is unknown
                            "Y<int> bar;\n";
        ASSERT_EQUALS("struct X<Bar<int>> ; "
                      "struct Y<int> ; "
                      "Y<int> bar ; "
                      "struct Y<int> { Foo < X<Bar<int>> > _foo ; } ; "
                      "struct X<Bar<int>> { Bar < int > t ; } ;",
                      tok(code));
    }

    void template37() { // #4544 - A<class B> a;
        {
            const char code[] = "class A { };\n"
                                "template<class T> class B {};\n"
                                "B<class A> b1;\n"
                                "B<A> b2;\n";
            ASSERT_EQUALS("class A { } ; class B<A> ; B<A> b1 ; B<A> b2 ; class B<A> { } ;",
                          tok(code));
        }
        {
            const char code[] = "struct A { };\n"
                                "template<class T> class B {};\n"
                                "B<struct A> b1;\n"
                                "B<A> b2;\n";
            ASSERT_EQUALS("struct A { } ; class B<A> ; B<A> b1 ; B<A> b2 ; class B<A> { } ;",
                          tok(code));
        }
        {
            const char code[] = "enum A { };\n"
                                "template<class T> class B {};\n"
                                "B<enum A> b1;\n"
                                "B<A> b2;\n";
            ASSERT_EQUALS("enum A { } ; class B<A> ; B<A> b1 ; B<A> b2 ; class B<A> { } ;",
                          tok(code));
        }
    }

    void template_unhandled() {
        // An unhandled template usage should not be simplified..
        ASSERT_EQUALS("x < int > ( ) ;", tok("x<int>();\n"));
    }

    void template38() { // #4832 - Crash on C++11 right angle brackets
        const char code[] = "template <class T> class A {\n"
                            "  T mT;\n"
                            "public:\n"
                            "  void foo() {}\n"
                            "};\n"
                            "\n"
                            "int main() {\n"
                            "    A<A<BLA>>   gna1;\n"
                            "    A<BLA>      gna2;\n"
                            "}\n";
        const char expected[] = "class A<BLA> ; "
                                "class A<A<BLA>> ; "
                                "int main ( ) { "
                                "A<A<BLA>> gna1 ; "
                                "A<BLA> gna2 ; "
                                "} "
                                "class A<BLA> { "
                                "BLA mT ; "
                                "public: "
                                "void foo ( ) { } "
                                "} ; "
                                "class A<A<BLA>> { "
                                "A<BLA> mT ; "
                                "public: "
                                "void foo ( ) { } "
                                "} ;";
        ASSERT_EQUALS(expected, tok(code));
    }

    void template39() { // #4742 - Used to freeze in 1.60
        const char code[] = "template<typename T> struct vector {\n"
                            "  operator T() const;\n"
                            "};\n"
                            "void f() {\n"
                            "  vector<vector<int>> v;\n"
                            "  const vector<int> vi = static_cast<vector<int>>(v);\n"
                            "}\n";
        (void)tok(code);
    }

    void template40() { // #5055 - false negatives when there is template specialization outside struct
        const char code[] = "struct A {\n"
                            "  template<typename T> struct X { T t; };\n"
                            "};\n"
                            "template<> struct A::X<int> { int *t; };\n";
        const char expected[] = "struct A { "
                                "struct X<int> ; "
                                "template < typename T > struct X { T t ; } ; "
                                "} ; "
                                "struct A :: X<int> { int * t ; } ;";
        ASSERT_EQUALS(expected, tok(code));
    }

    void template41() { // #4710 - const in template instantiation not handled perfectly
        const char code1[] = "template<class T> struct X { };\n"
                             "void f(const X<int> x) { }\n";
        ASSERT_EQUALS("struct X<int> ; "
                      "void f ( const X<int> x ) { } "
                      "struct X<int> { } ;", tok(code1));

        const char code2[] = "template<class T> T f(T t) { return t; }\n"
                             "int x() { return f<int>(123); }\n";
        ASSERT_EQUALS("int f<int> ( int t ) ; "
                      "int x ( ) { return f<int> ( 123 ) ; } "
                      "int f<int> ( int t ) { return t ; }", tok(code2));
    }

    void template42() { // #4878 cppcheck aborts in ext-blocks.cpp (clang testcode)
        const char code[] = "template<typename ...Args>\n"
                            "int f0(Args ...args) {\n"
                            "  return ^ {\n"
                            "    return sizeof...(Args);\n"
                            "  }() + ^ {\n"
                            "    return sizeof...(args);\n"
                            "  }();\n"
                            "}\n";
        ASSERT_THROW_INTERNAL(tok(code), SYNTAX);
    }

    void template43() { // #5097 - Assert due to '>>' in 'B<A<C>>' not being treated as end of template instantiation
        const char code[] = "template <typename T> struct E { typedef int Int; };\n"
                            "template <typename T> struct C { };\n"
                            "template <typename T> struct D { static int f() { return C<T>::f(); } };\n"
                            "template <typename T> inline int f2() { return D<T>::f(); }\n"
                            "template <typename T> int f1 (int x, T *) { int id = f2<T>(); return id; }\n"
                            "template <typename T> struct B { void f3(B<T> & other) { } };\n"
                            "struct A { };\n"
                            "template <> struct C<B<A>> {\n"
                            "    static int f() { return f1<B<A>>(0, reinterpret_cast<B<A>*>(E<void*>::Int(-1))); }\n"
                            "};\n"
                            "int main(void) {\n"
                            "    C<A> ca;\n"
                            "    return 0;\n"
                            "}\n";
        const char expected[] = "struct E<void*> ; "
                                "struct C<B<A>> ; "
                                "struct C<A> ; "
                                "struct D<B<A>> ; "
                                "int f2<B<A>> ( ) ; "
                                "int f1<B<A>> ( int x , B<A> * ) ; "
                                "struct B<A> ; "
                                "struct A { } ; "
                                "struct C<B<A>> { "
                                "static int f ( ) { "
                                "return f1<B<A>> ( 0 , reinterpret_cast < B<A> * > ( E<void*> :: Int ( -1 ) ) ) ; "
                                "} "
                                "} ; "
                                "int main ( ) { "
                                "C<A> ca ; "
                                "return 0 ; "
                                "} "
                                "struct B<A> { "
                                "void f3 ( B<A> & other ) { } "
                                "} ; "
                                "int f1<B<A>> ( int x , B<A> * ) { "
                                "int id ; id = f2<B<A>> ( ) ; "
                                "return id ; "
                                "} "
                                "int f2<B<A>> ( ) { "
                                "return D<B<A>> :: f ( ) ; "
                                "} "
                                "struct D<B<A>> { "
                                "static int f ( ) { "
                                "return C<B<A>> :: f ( ) ; "
                                "} "
                                "} ; "
                                "struct C<A> { } ; struct E<void*> { "
                                "} ;";
        ASSERT_EQUALS(expected, tok(code));
    }

    void template44() { // #5297
        const char code[] = "template<class T> struct StackContainer {\n"
                            "  void foo(int i) {\n"
                            "    if (0 >= 1 && i<0) {}\n"
                            "  }\n"
                            "};\n"
                            "template<class T> class ZContainer : public StackContainer<T> {};\n"
                            "struct FGSTensor {};\n"
                            "class FoldedZContainer : public ZContainer<FGSTensor> {};\n";
        const char expected[] = "struct StackContainer<FGSTensor> ; "
                                "class ZContainer<FGSTensor> ; "
                                "struct FGSTensor { } ; "
                                "class FoldedZContainer : public ZContainer<FGSTensor> { } ; "
                                "class ZContainer<FGSTensor> : public StackContainer<FGSTensor> { } ; "
                                "struct StackContainer<FGSTensor> { "
                                "void foo ( int i ) { "
                                "if ( 0 >= 1 && i < 0 ) { } "
                                "} "
                                "} ;";
        ASSERT_EQUALS(expected, tok(code));
    }

    void template45() { // #5814
        const char code[] = "namespace Constants { const int fourtytwo = 42; }\n"
                            "template <class T, int U> struct TypeMath {\n"
                            "  static const int mult = sizeof(T) * U;\n"
                            "};\n"
                            "template <class T> struct FOO {\n"
                            "  enum { value = TypeMath<T, Constants::fourtytwo>::mult };\n"
                            "};\n"
                            "FOO<int> foo;\n";
        const char expected[] = "namespace Constants { const int fourtytwo = 42 ; } "
                                "struct TypeMath<int,Constants::fourtytwo> ; "
                                "struct FOO<int> ; "
                                "FOO<int> foo ; "
                                "struct FOO<int> { "
                                "enum Anonymous0 { value = TypeMath<int,Constants::fourtytwo> :: mult } ; "
                                "} ; "
                                "struct TypeMath<int,Constants::fourtytwo> { "
                                "static const int mult = sizeof ( int ) * Constants :: fourtytwo ; "
                                "} ;";
        ASSERT_EQUALS(expected, tok(code, dinit(CheckOptions, $.debugwarnings = true)));
        ASSERT_EQUALS("", errout_str());
    }

    void template46() { // #5816
        ASSERT_NO_THROW(tok("template<class T, class U> struct A { static const int value = 0; };\n"
                            "template <class T> struct B {\n"
                            "  enum { value = A<typename T::type, int>::value };\n"
                            "};\n"));
        ASSERT_EQUALS("", errout_str());
        ASSERT_NO_THROW(tok("template <class T, class U> struct A {};\n"
                            "enum { e = sizeof(A<int, int>) };\n"
                            "template <class T, class U> struct B {};\n"));
        ASSERT_EQUALS("", errout_str());
        ASSERT_NO_THROW(tok("template<class T, class U> struct A { static const int value = 0; };\n"
                            "template<class T> struct B { typedef int type; };\n"
                            "template <class T> struct C {\n"
                            "  enum { value = A<typename B<T>::type, int>::value };\n"
                            "};\n"));
        ASSERT_EQUALS("", errout_str());
    }

    void template47() { // #6023
        ASSERT_NO_THROW(tok("template <typename T1, typename T2 = T3<T1> > class C1 {};\n"
                            "class C2 : public C1<C2> {};\n"));
        ASSERT_EQUALS("", errout_str());
    }

    void template48() { // #6134 (hang)
        (void)tok("template <int> int f( {  } );\n"
                  "int foo = f<1>(0);\n");
        ASSERT_EQUALS("", errout_str());
    }

    void template49() { // #6237
        const char code[] = "template <class T> class Fred { void f(); void g(); };\n"
                            "template <class T> void Fred<T>::f() { }\n"
                            "template <class T> void Fred<T>::g() { }\n"
                            "template void Fred<float>::f();\n"
                            "template void Fred<int>::g();\n";

        const char expected[] = "class Fred<float> ; "
                                "class Fred<int> ; "
                                "class Fred<float> { void f ( ) ; void g ( ) ; } ; "
                                "void Fred<float> :: f ( ) { } "
                                "void Fred<float> :: g ( ) { } "
                                "class Fred<int> { void f ( ) ; void g ( ) ; } ; "
                                "void Fred<int> :: f ( ) { } "
                                "void Fred<int> :: g ( ) { }";

        ASSERT_EQUALS(expected, tok(code));
    }

    void template50() { // #4272
        const char code[] = "template <class T> class Fred { void f(); };\n"
                            "template <class T> void Fred<T>::f() { }\n"
                            "template<> void Fred<float>::f() { }\n"
                            "template<> void Fred<int>::f() { }\n";

        const char expected[] = "class Fred<float> ; "
                                "class Fred<int> ; "
                                "template < > void Fred<float> :: f ( ) { } "
                                "template < > void Fred<int> :: f ( ) { } "
                                "class Fred<float> { void f ( ) ; } ; "
                                "void Fred<float> :: f ( ) { } "
                                "class Fred<int> { void f ( ) ; } ; "
                                "void Fred<int> :: f ( ) { }";

        ASSERT_EQUALS(expected, tok(code));
    }

    void template52() { // #6437
        const char code[] = "template <int value> int sum() {\n"
                            "  return value + sum<value/2>();\n"
                            "}\n"
                            "template<int x, int y> int calculate_value() {\n"
                            "  if (x != y) {\n"
                            "    return sum<x - y>();\n"
                            "  } else {\n"
                            "    return 0;\n"
                            "  }\n"
                            "}\n"
                            "int value = calculate_value<1,1>();\n";
        const char expected[] = "int sum<0> ( ) ; "
                                "int calculate_value<1,1> ( ) ; "
                                "int value ; value = calculate_value<1,1> ( ) ; "
                                "int calculate_value<1,1> ( ) { "
                                "if ( ( int ) 1 != ( int ) 1 ) { "
                                "return sum<0> ( ) ; "
                                "} else { "
                                "return 0 ; "
                                "} "
                                "} "
                                "int sum<0> ( ) { "
                                "return 0 + sum<0> ( ) ; "
                                "}";
        ASSERT_EQUALS(expected, tok(code));
    }

    void template53() { // #4335
        const char code[] = "template<int N> struct Factorial {\n"
                            "  enum { value = N * Factorial<N - 1>::value };\n"
                            "};\n"
                            "template <> struct Factorial<0> {\n"
                            "  enum { value = 1 };\n"
                            "};\n"
                            "const int x = Factorial<4>::value;\n";
        const char expected[] = "struct Factorial<0> ; "
                                "struct Factorial<4> ; "
                                "struct Factorial<3> ; "
                                "struct Factorial<2> ; "
                                "struct Factorial<1> ; "
                                "struct Factorial<0> { "
                                "enum Anonymous1 { value = 1 } ; "
                                "} ; "
                                "const int x = Factorial<4> :: value ; "
                                "struct Factorial<4> { "
                                "enum Anonymous0 { value = ( int ) 4 * Factorial<3> :: value } ; "
                                "} ; "
                                "struct Factorial<3> { "
                                "enum Anonymous0 { value = ( int ) 3 * Factorial<2> :: value } ; "
                                "} ; "
                                "struct Factorial<2> { "
                                "enum Anonymous0 { value = ( int ) 2 * Factorial<1> :: value } ; "
                                "} ; "
                                "struct Factorial<1> { "
                                "enum Anonymous0 { value = ( int ) 1 * Factorial<0> :: value } ; "
                                "} ;";
        ASSERT_EQUALS(expected, tok(code, dinit(CheckOptions, $.debugwarnings = true)));
        ASSERT_EQUALS("", errout_str());
    }

    void template54() { // #6587 (use-after-free)
        (void)tok("template<typename _Tp> _Tp* fn();\n"
                  "template <class T> struct A {\n"
                  "  template <class U, class S = decltype(fn<T>())>\n"
                  "  struct B { };\n"
                  "};\n"
                  "A<int> a;\n");
    }

    void template55() { // #6604
        // Avoid constconstconst in macro instantiations
        ASSERT_EQUALS(
            "template < class T > class AtSmartPtr : public ConstCastHelper < AtSmartPtr < const T > , T > { "
            "friend struct ConstCastHelper < AtSmartPtr < const T > , T > ; "
            "AtSmartPtr ( const AtSmartPtr < T > & r ) ; "
            "} ;",
            tok("template<class T> class AtSmartPtr : public ConstCastHelper<AtSmartPtr<const T>, T>\n"
                "{\n"
                "    friend struct ConstCastHelper<AtSmartPtr<const T>, T>;\n"
                "    AtSmartPtr(const AtSmartPtr<T>& r);\n"
                "};\n"));

        // Similar problem can also happen with ...
        ASSERT_EQUALS(
            "struct A<int> ; "
            "struct A<int...> ; "
            "A<int> a ( 0 ) ; "
            "struct A<int> { "
            "A<int> ( int * p ) { ( A<int...> * ) ( p ) ; } "
            "} ; "
            "struct A<int...> { "
            "A<int...> ( int * p ) { "
            "( A<int...> * ) ( p ) ; "
            "} } ;",
            tok("template <typename... T> struct A\n"
                "{\n"
                "    A(T* p) {\n"
                "        (A<T...>*)(p);\n"
                "    }\n"
                "};\n"
                "A<int> a(0);\n"));
    }

    void template56() { // #7117
        const char code[] = "template<bool B> struct Foo {\n"
                            "  std::array<int, B ? 1 : 2> mfoo;\n"
                            "};\n"
                            "void foo() {\n"
                            "  Foo<true> myFoo;\n"
                            "}\n";
        const char expected[] = "struct Foo<true> ; "
                                "void foo ( ) { "
                                "Foo<true> myFoo ; "
                                "} struct Foo<true> { "
                                "std :: array < int , 1 > mfoo ; "
                                "} ;";
        ASSERT_EQUALS(expected, tok(code, dinit(CheckOptions, $.debugwarnings = true)));
        ASSERT_EQUALS("", errout_str());
    }

    void template57() { // #7891
        const char code[] = "template<class T> struct Test { Test(T); };\n"
                            "Test<unsigned long> test( 0 );\n";
        const char exp[] = "struct Test<unsignedlong> ; "
                           "Test<unsignedlong> test ( 0 ) ; "
                           "struct Test<unsignedlong> { Test<unsignedlong> ( unsigned long ) ; } ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template58() { // #6021
        const char code[] = "template <typename A>\n"
                            "void TestArithmetic() {\n"
                            "  x(1 * CheckedNumeric<A>());\n"
                            "}\n"
                            "void foo() {\n"
                            "  TestArithmetic<int>();\n"
                            "}\n";
        const char exp[] = "void TestArithmetic<int> ( ) ; "
                           "void foo ( ) {"
                           " TestArithmetic<int> ( ) ; "
                           "} "
                           "void TestArithmetic<int> ( ) {"
                           " x ( 1 * CheckedNumeric < int > ( ) ) ; "
                           "}";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template59() { // #8051
        const char code[] = "template<int N>\n"
                            "struct Factorial {\n"
                            "    enum FacHelper { value = N * Factorial<N - 1>::value };\n"
                            "};\n"
                            "template <>\n"
                            "struct Factorial<0> {\n"
                            "    enum FacHelper { value = 1 };\n"
                            "};\n"
                            "template<int DiagonalDegree>\n"
                            "int diagonalGroupTest() {\n"
                            "    return Factorial<DiagonalDegree>::value;\n"
                            "}\n"
                            "int main () {\n"
                            "    return diagonalGroupTest<4>();\n"
                            "}\n";
        const char exp[] = "struct Factorial<0> ; "
                           "struct Factorial<4> ; "
                           "struct Factorial<3> ; "
                           "struct Factorial<2> ; "
                           "struct Factorial<1> ; "
                           "struct Factorial<0> { enum FacHelper { value = 1 } ; } ; "
                           "int diagonalGroupTest<4> ( ) ; "
                           "int main ( ) { return diagonalGroupTest<4> ( ) ; } "
                           "int diagonalGroupTest<4> ( ) { return Factorial<4> :: value ; } "
                           "struct Factorial<4> { enum FacHelper { value = ( int ) 4 * Factorial<3> :: value } ; } ; "
                           "struct Factorial<3> { enum FacHelper { value = ( int ) 3 * Factorial<2> :: value } ; } ; "
                           "struct Factorial<2> { enum FacHelper { value = ( int ) 2 * Factorial<1> :: value } ; } ; "
                           "struct Factorial<1> { enum FacHelper { value = ( int ) 1 * Factorial<0> :: value } ; } ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template60() { // Extracted from Clang testfile
        const char code[] = "template <typename T> struct S { typedef int type; };\n"
                            "template <typename T> void f() {}\n"
                            "template <typename T> void h() { f<typename S<T>::type(0)>(); }\n"
                            "\n"
                            "void j() { h<int>(); }\n";
        const char exp[] = "struct S<int> ; "
                           "void f<S<int>::type(0)> ( ) ; "
                           "void h<int> ( ) ; "
                           "void j ( ) { h<int> ( ) ; } "
                           "void h<int> ( ) { f<S<int>::type(0)> ( ) ; } "
                           "struct S<int> { } ; "
                           "void f<S<int>::type(0)> ( ) { }";
        const char act[] = "template < typename T > struct S { } ; "
                           "void f<S<int>::type(0)> ( ) ; "
                           "void h<int> ( ) ; "
                           "void j ( ) { h<int> ( ) ; } "
                           "void h<int> ( ) { f<S<int>::type(0)> ( ) ; } "
                           "void f<S<int>::type(0)> ( ) { }";
        TODO_ASSERT_EQUALS(exp, act, tok(code));
    }

    void template61() { // hang in daca, code extracted from kodi
        const char code[] = "template <typename T> struct Foo {};\n"
                            "template <typename T> struct Bar {\n"
                            "  void f1(Bar<T> x) {}\n"
                            "  Foo<Bar<T>> f2() { }\n"
                            "};\n"
                            "Bar<int> c;\n";
        const char exp[] = "struct Foo<Bar<int>> ; "
                           "struct Bar<int> ; "
                           "Bar<int> c ; "
                           "struct Bar<int> {"
                           " void f1 ( Bar<int> x ) { }"
                           " Foo<Bar<int>> f2 ( ) { } "
                           "} ; "
                           "struct Foo<Bar<int>> { } ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template62() { // #8314
        const char code[] = "template <class T> struct C1 {};\n"
                            "template <class T> void f() { x = y ? C1<int>::allocate(1) : 0; }\n"
                            "template <class T, unsigned S> class C3 {};\n"
                            "template <class T, unsigned S> C3<T, S>::C3(const C3<T, S> &v) { C1<T *> c1; }\n"
                            "C3<int,6> c3;\n";
        const char exp[] = "struct C1<int*> ; "
                           "template < class T > void f ( ) { x = y ? ( C1 < int > :: allocate ( 1 ) ) : 0 ; } "
                           "class C3<int,6> ; "
                           "C3<int,6> c3 ; "
                           "class C3<int,6> { } ; "
                           "C3<int,6> :: C3<int,6> ( const C3<int,6> & v ) { C1<int*> c1 ; } "
                           "struct C1<int*> { } ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template63() { // #8576
        const char code[] = "template<class T> struct TestClass { T m_hi; };\n"
                            "TestClass<std::auto_ptr<v>> objTest3;\n";
        const char exp[] = "struct TestClass<std::auto_ptr<v>> ; "
                           "TestClass<std::auto_ptr<v>> objTest3 ; "
                           "struct TestClass<std::auto_ptr<v>> { std :: auto_ptr < v > m_hi ; } ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template64() { // #8683
        const char code[] = "template <typename T>\n"
                            "bool foo(){return true;}\n"
                            "struct A {\n"
                            "template<int n>\n"
                            "void t_func()\n"
                            "{\n"
                            "     if( n != 0 || foo<int>());\n"
                            "}\n"
                            "void t_caller()\n"
                            "{\n"
                            "    t_func<0>();\n"
                            "    t_func<1>();\n"
                            "}\n"
                            "};\n";
        const char exp[] = "bool foo<int> ( ) ; "
                           "struct A { "
                           "void t_func<0> ( ) ; "
                           "void t_func<1> ( ) ; "
                           "void t_caller ( ) "
                           "{ "
                           "t_func<0> ( ) ; "
                           "t_func<1> ( ) ; "
                           "} "
                           "} ; "
                           "void A :: t_func<0> ( ) "
                           "{ "
                           "if ( ( int ) 0 != 0 || foo<int> ( ) ) { ; } "
                           "} "
                           "void A :: t_func<1> ( ) "
                           "{ "
                           "if ( ( int ) 1 != 0 || foo<int> ( ) ) { ; } "
                           "} "
                           "bool foo<int> ( ) { return true ; }";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template65() { // #8321 (crash)
        const char code[] = "namespace bpp\n"
                            "{\n"
                            "template<class N, class E, class DAGraphImpl>\n"
                            "class AssociationDAGraphImplObserver :\n"
                            "  public AssociationGraphImplObserver<N, E, DAGraphImpl>\n"
                            "{};\n"
                            "template<class N, class E>\n"
                            "using AssociationDAGlobalGraphObserver =  AssociationDAGraphImplObserver<N, E, DAGlobalGraph>;\n"
                            "}\n"
                            "using namespace bpp;\n"
                            "using namespace std;\n"
                            "int main() {\n"
                            "  AssociationDAGlobalGraphObserver<string,unsigned int> grObs;\n"
                            " return 1;\n"
                            "}\n";
        const char exp[] = "namespace bpp "
                           "{ "
                           "class AssociationDAGraphImplObserver<string,unsignedint,DAGlobalGraph> ; "
                           "} "
                           "using namespace bpp ; "
                           "int main ( ) { "
                           "bpp :: AssociationDAGraphImplObserver<string,unsignedint,DAGlobalGraph> grObs ; "
                           "return 1 ; "
                           "} class bpp :: AssociationDAGraphImplObserver<string,unsignedint,DAGlobalGraph> : "
                           "public AssociationGraphImplObserver < std :: string , unsigned int , DAGlobalGraph > "
                           "{ } ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template66() { // #8725
        const char code[] = "template <class T> struct Fred {\n"
                            "    const int ** foo();\n"
                            "};\n"
                            "template <class T> const int ** Fred<T>::foo() { return nullptr; }\n"
                            "Fred<int> fred;\n";
        const char exp[] = "struct Fred<int> ; "
                           "Fred<int> fred ; "
                           "struct Fred<int> { "
                           "const int * * foo ( ) ; "
                           "} ; "
                           "const int * * Fred<int> :: foo ( ) { return nullptr ; }";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template67() { // ticket #8122
        const char code[] = "template <class T> struct Container {\n"
                            "  Container();\n"
                            "  Container(const Container &);\n"
                            "  Container & operator = (const Container &);\n"
                            "  ~Container();\n"
                            "  T* mElements;\n"
                            "  const Container * c;\n"
                            "};\n"
                            "template <class T> Container<T>::Container() : mElements(nullptr), c(nullptr) {}\n"
                            "template <class T> Container<T>::Container(const Container & x) { nElements = x.nElements; c = x.c; }\n"
                            "template <class T> Container<T> & Container<T>::operator = (const Container & x) { mElements = x.mElements; c = x.c; return *this; }\n"
                            "template <class T> Container<T>::~Container() {}\n"
                            "Container<int> intContainer;\n";

        const char expected[] = "struct Container<int> ; "
                                "Container<int> intContainer ; "
                                "struct Container<int> { "
                                "Container<int> ( ) ; "
                                "Container<int> ( const Container<int> & ) ; "
                                "Container<int> & operator= ( const Container<int> & ) ; "
                                "~ Container<int> ( ) ; "
                                "int * mElements ; "
                                "const Container<int> * c ; "
                                "} ; "
                                "Container<int> :: Container<int> ( ) : mElements ( nullptr ) , c ( nullptr ) { } "
                                "Container<int> :: Container<int> ( const Container<int> & x ) { nElements = x . nElements ; c = x . c ; } "
                                "Container<int> & Container<int> :: operator= ( const Container<int> & x ) { mElements = x . mElements ; c = x . c ; return * this ; } "
                                "Container<int> :: ~ Container<int> ( ) { }";

        ASSERT_EQUALS(expected, tok(code));
    }

    void template68() {
        const char code[] = "template <class T> union Fred {\n"
                            "    char dummy[sizeof(T)];\n"
                            "    T value;\n"
                            "};\n"
                            "Fred<int> fred;\n";
        const char exp[] = "union Fred<int> ; "
                           "Fred<int> fred ; "
                           "union Fred<int> { "
                           "char dummy [ sizeof ( int ) ] ; "
                           "int value ; "
                           "} ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template69() { // #8791
        const char code[] = "class Test {\n"
                            "    int test;\n"
                            "    template <class T> T lookup() { return test; }\n"
                            "    int Fun() { return lookup<int>(); }\n"
                            "};\n";
        const char exp[] = "class Test { "
                           "int test ; "
                           "int lookup<int> ( ) ; "
                           "int Fun ( ) { return lookup<int> ( ) ; } "
                           "} ; "
                           "int Test :: lookup<int> ( ) { return test ; }";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template70() { // #5289
        const char code[] = "template<typename T, typename V, int KeySize = 0> class Bar;\n"
                            "template<>\n"
                            "class Bar<void, void> {\n"
                            "};\n"
                            "template<typename K, typename V, int KeySize>\n"
                            "class Bar : private Bar<void, void> {\n"
                            "   void foo() { }\n"
                            "};\n";
        const char exp[] = "template < typename T , typename V , int KeySize = 0 > class Bar ; "
                           "class Bar<void,void> ; "
                           "class Bar<void,void> { "
                           "} ; "
                           "template < typename K , typename V , int KeySize = 0 > "
                           "class Bar : private Bar<void,void> { "
                           "void foo ( ) { } "
                           "} ;";
        const char act[] = "template < typename T , typename V , int KeySize = 0 > class Bar ; "
                           "class Bar<void,void> { "
                           "} ; "
                           "class Bar<void,void> ; "
                           "template < typename K , typename V , int KeySize = 0 > "
                           "class Bar : private Bar<void,void> { "
                           "void foo ( ) { } "
                           "} ;";
        TODO_ASSERT_EQUALS(exp, act, tok(code));
    }

    void template71() { // #8821
        const char code[] = "int f1(int * pInterface, int x) { return 0; }\n"
                            "\n"
                            "template< class interface_type > class Reference {\n"
                            "  template< class interface_type > int i();\n"
                            "  int *pInterface;\n"
                            "};\n"
                            "\n"
                            "template< class interface_type > int Reference< interface_type >::i() {\n"
                            "    return f1(pInterface, interface_type::static_type());\n"
                            "}\n"
                            "\n"
                            "Reference< class XPropertyList > dostuff();\n";
        const char exp[] = "int f1 ( int * pInterface , int x ) { return 0 ; } "
                           "class Reference<XPropertyList> ; "
                           "Reference<XPropertyList> dostuff ( ) ; "
                           "class Reference<XPropertyList> { template < class XPropertyList > int i ( ) ; int * pInterface ; } ; "
                           "int Reference<XPropertyList> :: i ( ) { return f1 ( pInterface , XPropertyList :: static_type ( ) ) ; }";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template72() {
        const char code[] = "template <typename N, typename P> class Tokenizer;\n"
                            "const Tokenizer<Node, Path> *tokenizer() const;\n"
                            "template <typename N, typename P>\n"
                            "Tokenizer<N, P>::Tokenizer() { }\n";
        const char exp[] = "template < typename N , typename P > class Tokenizer ; "
                           "const Tokenizer < Node , Path > * tokenizer ( ) const ; "
                           "template < typename N , typename P > "
                           "Tokenizer < N , P > :: Tokenizer ( ) { }";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template73() {
        const char code[] = "template<typename T>\n"
                            "void keep_range(T& value, const T mini, const T maxi){}\n"
                            "template void keep_range<float>(float& v, const float l, const float u);\n"
                            "template void keep_range<int>(int& v, const int l, const int u);\n";
        const char exp[] = "void keep_range<float> ( float & value , const float mini , const float maxi ) ; "
                           "void keep_range<int> ( int & value , const int mini , const int maxi ) ; "
                           "void keep_range<float> ( float & value , const float mini , const float maxi ) { } "
                           "void keep_range<int> ( int & value , const int mini , const int maxi ) { }";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template74() {
        const char code[] = "template <class T> class BTlist { };\n"
                            "class PushBackStreamBuf {\n"
                            "public:\n"
                            "    void pushBack(const BTlist<int> &vec);\n"
                            "};\n";
        const char exp[] = "class BTlist<int> ; "
                           "class PushBackStreamBuf { "
                           "public: "
                           "void pushBack ( const BTlist<int> & vec ) ; "
                           "} ; "
                           "class BTlist<int> { } ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template75() {
        const char code[] = "template<typename T>\n"
                            "T foo(T& value){ return value; }\n"
                            "template std::vector<std::vector<int>> foo<std::vector<std::vector<int>>>(std::vector<std::vector<int>>& v);\n";
        const char exp[] = "std :: vector < std :: vector < int > > foo<std::vector<std::vector<int>>> ( std :: vector < std :: vector < int > > & value ) ; "
                           "std :: vector < std :: vector < int > > foo<std::vector<std::vector<int>>> ( std :: vector < std :: vector < int > > & value ) { return value ; }";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template76() {
        const char code[] = "namespace NS {\n"
                            "    template<typename T> T foo(T& value) { return value; }\n"
                            "    template std::vector<std::vector<int>> foo<std::vector<std::vector<int>>>(std::vector<std::vector<int>>& v);\n"
                            "}\n"
                            "std::vector<std::vector<int>> v;\n"
                            "v = foo<std::vector<std::vector<int>>>(v);\n";
        const char exp[] = "namespace NS { "
                           "std :: vector < std :: vector < int > > foo<std::vector<std::vector<int>>> ( std :: vector < std :: vector < int > > & value ) ; "
                           "} "
                           "std :: vector < std :: vector < int > > v ; "
                           "v = foo<std::vector<std::vector<int>>> ( v ) ; "
                           "std :: vector < std :: vector < int > > NS :: foo<std::vector<std::vector<int>>> ( std :: vector < std :: vector < int > > & value ) { return value ; }";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template77() {
        const char code[] = "template<typename T>\n"
                            "struct is_void : std::false_type { };\n"
                            "template<>\n"
                            "struct is_void<void> : std::true_type { };\n"
                            "int main() {\n"
                            "    std::cout << is_void<char>::value << std::endl;\n"
                            "    std::cout << is_void<void>::value << std::endl;\n"
                            "}\n";
        const char exp[] = "struct is_void<void> ; "
                           "struct is_void<char> ; "
                           "struct is_void<void> : std :: true_type { } ; "
                           "int main ( ) { "
                           "std :: cout << is_void<char> :: value << std :: endl ; "
                           "std :: cout << is_void<void> :: value << std :: endl ; "
                           "} "
                           "struct is_void<char> : std :: false_type { } ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template78() {
        const char code[] = "template <typename>\n"
                            "struct Base { };\n"
                            "struct S : Base <void>::Type { };\n";
        const char exp[] = "struct Base<void> ; "
                           "struct S : Base<void> :: Type { } ; "
                           "struct Base<void> { } ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template79() { // #5133
        const char code[] = "class Foo {\n"
                            "public:\n"
                            "    template<typename T> void foo() { bar<T>(); }\n"
                            "private:\n"
                            "    template<typename T> void bar() { bazz(); }\n"
                            "    void bazz() { }\n"
                            "};\n"
                            "void some_func() {\n"
                            "    Foo x;\n"
                            "    x.foo<int>();\n"
                            "}\n";
        const char exp[] = "class Foo { "
                           "public: "
                           "void foo<int> ( ) ; "
                           "private: "
                           "void bar<int> ( ) ; "
                           "void bazz ( ) { } "
                           "} ; "
                           "void some_func ( ) { "
                           "Foo x ; "
                           "x . foo<int> ( ) ; "
                           "} "
                           "void Foo :: foo<int> ( ) { bar<int> ( ) ; } "
                           "void Foo :: bar<int> ( ) { bazz ( ) ; }";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template80() {
        const char code[] = "class Fred {\n"
                            "    template <typename T> T foo(T t) const { return t; }\n"
                            "};\n"
                            "const void * p = Fred::foo<const void *>(nullptr);\n";
        const char exp[] = "class Fred { "
                           "const void * foo<constvoid*> ( const void * t ) const ; "
                           "} ; "
                           "const void * p ; p = Fred :: foo<constvoid*> ( nullptr ) ; "
                           "const void * Fred :: foo<constvoid*> ( const void * t ) const { return t ; }";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template81() {
        const char code[] = "template <typename Type>\n"
                            "struct SortWith {\n"
                            "    SortWith(Type);\n"
                            "};\n"
                            "template <typename Type>\n"
                            "SortWith<Type>::SortWith(Type) {}\n"
                            "int main() {\n"
                            "    SortWith<int>(0);\n"
                            "}\n";
        const char exp[] = "template < typename Type > "
                           "struct SortWith { "
                           "SortWith ( Type ) ; "
                           "} ; "
                           "SortWith<int> :: SortWith<int> ( int ) ; "
                           "int main ( ) { "
                           "SortWith<int> ( 0 ) ; "
                           "} "
                           "SortWith<int> :: SortWith<int> ( int ) { }";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template82() { // 8603
        const char code[] = "typedef int comp;\n"
                            "const int f16=16;\n"
                            "template<int x>\n"
                            "class tvec2 {};\n"
                            "template<int x>\n"
                            "class tvec3 {};\n"
                            "namespace swizzle {\n"
                            "template <comp> void swizzle(tvec2<f16> v) { }\n"
                            "template <comp x, comp y> void swizzle(tvec3<f16> v) { }\n"
                            "}\n"
                            "void foo() {\n"
                            "  using namespace swizzle;\n"
                            "  tvec2<f16> tt2;\n"
                            "  swizzle<1>(tt2);\n"
                            "  tvec3<f16> tt3;\n"
                            "  swizzle<2,3>(tt3);\n"
                            "}\n";
        const char exp[] = "const int f16 = 16 ; "
                           "class tvec2<f16> ; "
                           "class tvec3<f16> ; "
                           "namespace swizzle { "
                           "void swizzle<1> ( tvec2<f16> v ) ; "
                           "void swizzle<2,3> ( tvec3<f16> v ) ; "
                           "} "
                           "void foo ( ) { "
                           "using namespace swizzle ; "
                           "tvec2<f16> tt2 ; "
                           "swizzle :: swizzle<1> ( tt2 ) ; "
                           "tvec3<f16> tt3 ; "
                           "swizzle :: swizzle<2,3> ( tt3 ) ; "
                           "} "
                           "void swizzle :: swizzle<2,3> ( tvec3<f16> v ) { } "
                           "void swizzle :: swizzle<1> ( tvec2<f16> v ) { } "
                           "class tvec3<f16> { } ; "
                           "class tvec2<f16> { } ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template83() { // #8867
        const char code[] = "template<typename Task>\n"
                            "class MultiConsumer {\n"
                            "    MultiConsumer();\n"
                            "};\n"
                            "template<typename Task>\n"
                            "MultiConsumer<Task>::MultiConsumer() : sizeBuffer(0) {}\n"
                            "MultiReads::MultiReads() {\n"
                            "    mc = new MultiConsumer<reads_packet>();\n"
                            "}\n";
        const char exp[] = "template < typename Task > " // TODO: this should be expanded
                           "class MultiConsumer { "
                           "MultiConsumer ( ) ; "
                           "} ; "
                           "MultiConsumer<reads_packet> :: MultiConsumer<reads_packet> ( ) ; "
                           "MultiReads :: MultiReads ( ) { "
                           "mc = new MultiConsumer<reads_packet> ( ) ; "
                           "} "
                           "MultiConsumer<reads_packet> :: MultiConsumer<reads_packet> ( ) : sizeBuffer ( 0 ) { }";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template84() { // #8880
        {
            const char code[] = "template <class b, int c, class>\n"
                                "auto d() -> typename a<decltype(b{})>::e {\n"
                                "  d<int, c, int>();\n"
                                "}\n";
            const char exp[] = "template < class b , int c , class > "
                               "auto d ( ) . a < decltype ( b { } ) > :: e { "
                               "d < int , c , int > ( ) ; "
                               "}";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            const char code[] = "template <class b, int c, class>\n"
                                "auto d() -> typename a<decltype(b{})>::e {\n"
                                "  d<int, c, int>();\n"
                                "}\n"
                                "void foo() { d<char, 1, int>(); }\n";
            const char exp[] = "auto d<char,1,int> ( ) . a < char > :: e ; "
                               "auto d<int,1,int> ( ) . a < int > :: e ; "
                               "void foo ( ) { d<char,1,int> ( ) ; } "
                               "auto d<char,1,int> ( ) . a < char > :: e { "
                               "d<int,1,int> ( ) ; "
                               "} "
                               "auto d<int,1,int> ( ) . a < int > :: e { "
                               "d<int,1,int> ( ) ; "
                               "}";
            ASSERT_EQUALS(exp, tok(code));
        }
    }

    void template85() { // #8902 - crash
        const char code[] = "template<typename T>\n"
                            "struct C\n"
                            "{\n"
                            "  template<typename U, typename std::enable_if<(!std::is_fundamental<U>::value)>::type* = nullptr>\n"
                            "  void foo();\n"
                            "};\n"
                            "extern template void C<int>::foo<int, nullptr>();\n"
                            "template<typename T>\n"
                            "template<typename U, typename std::enable_if<(!std::is_fundamental<U>::value)>::type>\n"
                            "void C<T>::foo() {}\n";
        // @todo the output is very wrong but we are only worried about the crash for now
        (void)tok(code);
    }

    void template86() { // crash
        const char code[] = "struct S {\n"
                            "  S();\n"
                            "};\n"
                            "template <typename T>\n"
                            "struct U {\n"
                            "  static S<T> u;\n"
                            "};\n"
                            "template <typename T>\n"
                            "S<T> U<T>::u;\n"
                            "template S<int> U<int>::u;\n"
                            "S<int> &i = U<int>::u;\n";
        (void)tok(code);
    }

    void template87() {
        const char code[] = "template<typename T>\n"
                            "T f1(T t) { return t; }\n"
                            "template const char * f1<const char *>(const char *);\n"
                            "template const char & f1<const char &>(const char &);\n";
        const char exp[] = "const char * f1<constchar*> ( const char * t ) ; "
                           "const char & f1<constchar&> ( const char & t ) ; "
                           "const char * f1<constchar*> ( const char * t ) { return t ; } "
                           "const char & f1<constchar&> ( const char & t ) { return t ; }";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template88() { // #6183.cpp
        const char code[] = "class CTest {\n"
                            "public:\n"
                            "    template <typename T>\n"
                            "    static void Greeting(T val) {\n"
                            "        std::cout << val << std::endl;\n"
                            "    }\n"
                            "private:\n"
                            "    static void SayHello() {\n"
                            "        std::cout << \"Hello World!\" << std::endl;\n"
                            "    }\n"
                            "};\n"
                            "template<>\n"
                            "void CTest::Greeting(bool) {\n"
                            "	CTest::SayHello();\n"
                            "}\n"
                            "int main() {\n"
                            "    CTest::Greeting<bool>(true);\n"
                            "    return 0;\n"
                            "}\n";
        const char exp[] = "class CTest { "
                           "public: "
                           "static void Greeting<bool> ( bool ) ; "
                           "template < typename T > "
                           "static void Greeting ( T val ) { "
                           "std :: cout << val << std :: endl ; "
                           "} "
                           "private: "
                           "static void SayHello ( ) { "
                           "std :: cout << \"Hello World!\" << std :: endl ; "
                           "} "
                           "} ; "
                           "void CTest :: Greeting<bool> ( bool ) { "
                           "CTest :: SayHello ( ) ; "
                           "} "
                           "int main ( ) { "
                           "CTest :: Greeting<bool> ( true ) ; "
                           "return 0 ; "
                           "}";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template89() { // #8917
        const char code[] = "struct Fred {\n"
                            "    template <typename T> static void foo() { }\n"
                            "};\n"
                            "template void Fred::foo<char>();\n"
                            "template void Fred::foo<float>();\n"
                            "template <> void Fred::foo<bool>() { }\n"
                            "template <> void Fred::foo<int>() { }\n";
        const char exp[] = "struct Fred { "
                           "static void foo<int> ( ) ; "
                           "static void foo<bool> ( ) ; "
                           "static void foo<char> ( ) ; "
                           "static void foo<float> ( ) ; "
                           "} ; "
                           "void Fred :: foo<bool> ( ) { } "
                           "void Fred :: foo<int> ( ) { } "
                           "void Fred :: foo<char> ( ) { } "
                           "void Fred :: foo<float> ( ) { }";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template90() { // crash
        const char code[] = "template <typename T> struct S1 {};\n"
                            "void f(S1<double>) {}\n"
                            "template <typename T>\n"
                            "decltype(S1<T>().~S1<T>()) fun1() {};\n";
        const char exp[] = "struct S1<double> ; "
                           "void f ( S1<double> ) { } "
                           "template < typename T > "
                           "decltype ( S1 < T > ( ) . ~ S1 < T > ( ) ) fun1 ( ) { } ; "
                           "struct S1<double> { } ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template91() {
        {
            const char code[] = "template<typename T> T foo(T t) { return t; }\n"
                                "template<> char foo<char>(char a) { return a; }\n"
                                "template<> int foo<int>(int a) { return a; }\n"
                                "template float foo<float>(float);\n"
                                "template double foo<double>(double);\n";
            const char exp[] = "int foo<int> ( int a ) ; "
                               "char foo<char> ( char a ) ; "
                               "float foo<float> ( float t ) ; "
                               "double foo<double> ( double t ) ; "
                               "char foo<char> ( char a ) { return a ; } "
                               "int foo<int> ( int a ) { return a ; } "
                               "float foo<float> ( float t ) { return t ; } "
                               "double foo<double> ( double t ) { return t ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            const char code[] = "struct Fred {\n"
                                "    template<typename T> T foo(T t) { return t; }\n"
                                "    template<> char foo<char>(char a) { return a; }\n"
                                "    template<> int foo<int>(int a) { return a; }\n"
                                "};\n"
                                "template float Fred::foo<float>(float);\n"
                                "template double Fred::foo<double>(double);\n";
            const char exp[] = "struct Fred { "
                               "int foo<int> ( int a ) ; "
                               "char foo<char> ( char a ) ; "
                               "float foo<float> ( float t ) ; "
                               "double foo<double> ( double t ) ; "
                               "char foo<char> ( char a ) { return a ; } "
                               "int foo<int> ( int a ) { return a ; } "
                               "} ; "
                               "float Fred :: foo<float> ( float t ) { return t ; } "
                               "double Fred :: foo<double> ( double t ) { return t ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            const char code[] = "namespace NS1 {\n"
                                "    namespace NS2 {\n"
                                "        template<typename T> T foo(T t) { return t; }\n"
                                "        template<> char foo<char>(char a) { return a; }\n"
                                "        template<> int foo<int>(int a) { return a; }\n"
                                "        template short NS2::foo<short>(short);\n"
                                "        template long NS1::NS2::foo<long>(long);\n"
                                "    }\n"
                                "    template float NS2::foo<float>(float);\n"
                                "    template bool NS1::NS2::foo<bool>(bool);\n"
                                "}\n"
                                "template double NS1::NS2::foo<double>(double);\n";
            const char exp[] = "namespace NS1 { "
                               "namespace NS2 { "
                               "int foo<int> ( int a ) ; "
                               "char foo<char> ( char a ) ; "
                               "short foo<short> ( short t ) ; "
                               "long foo<long> ( long t ) ; "
                               "float foo<float> ( float t ) ; "
                               "bool foo<bool> ( bool t ) ; "
                               "double foo<double> ( double t ) ; "
                               "char foo<char> ( char a ) { return a ; } "
                               "int foo<int> ( int a ) { return a ; } "
                               "} "
                               "} "
                               "short NS1 :: NS2 :: foo<short> ( short t ) { return t ; } "
                               "long NS1 :: NS2 :: foo<long> ( long t ) { return t ; } "
                               "float NS1 :: NS2 :: foo<float> ( float t ) { return t ; } "
                               "bool NS1 :: NS2 :: foo<bool> ( bool t ) { return t ; } "
                               "double NS1 :: NS2 :: foo<double> ( double t ) { return t ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            const char code[] = "namespace NS1 {\n"
                                "    namespace NS {\n"
                                "        template<typename T> T foo(T t) { return t; }\n"
                                "        template<> char foo<char>(char a) { return a; }\n"
                                "        template<> int foo<int>(int a) { return a; }\n"
                                "        template short NS::foo<short>(short);\n"
                                "        template long NS1::NS::foo<long>(long);\n"
                                "    }\n"
                                "    template float NS::foo<float>(float);\n"
                                "    template bool NS1::NS::foo<bool>(bool);\n"
                                "}\n"
                                "template double NS1::NS::foo<double>(double);\n";
            const char exp[] = "namespace NS1 { "
                               "namespace NS { "
                               "int foo<int> ( int a ) ; "
                               "char foo<char> ( char a ) ; "
                               "short foo<short> ( short t ) ; "
                               "long foo<long> ( long t ) ; "
                               "float foo<float> ( float t ) ; "
                               "bool foo<bool> ( bool t ) ; "
                               "double foo<double> ( double t ) ; "
                               "char foo<char> ( char a ) { return a ; } "
                               "int foo<int> ( int a ) { return a ; } "
                               "} "
                               "} "
                               "short NS1 :: NS :: foo<short> ( short t ) { return t ; } "
                               "long NS1 :: NS :: foo<long> ( long t ) { return t ; } "
                               "float NS1 :: NS :: foo<float> ( float t ) { return t ; } "
                               "bool NS1 :: NS :: foo<bool> ( bool t ) { return t ; } "
                               "double NS1 :: NS :: foo<double> ( double t ) { return t ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
    }

    void template92() {
        const char code[] = "template<class T> void foo(T const& t) { }\n"
                            "template<> void foo<double>(double const& d) { }\n"
                            "template void foo<float>(float const& f);\n"
                            "int main() {\n"
                            "    foo<int>(2);\n"
                            "    foo<double>(3.14);\n"
                            "    foo<float>(3.14f);\n"
                            "}\n";
        const char exp[] = "void foo<double> ( const double & d ) ; "
                           "void foo<float> ( const float & t ) ; "
                           "void foo<int> ( const int & t ) ; "
                           "void foo<double> ( const double & d ) { } "
                           "int main ( ) { "
                           "foo<int> ( 2 ) ; "
                           "foo<double> ( 3.14 ) ; "
                           "foo<float> ( 3.14f ) ; "
                           "} "
                           "void foo<float> ( const float & t ) { } "
                           "void foo<int> ( const int & t ) { }";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template93() { // crash
        const char code[] = "template <typename Iterator>\n"
                            "void ForEach() { }\n"
                            "template <typename Type>\n"
                            "class Vector2 : public Vector {\n"
                            "    template <typename Iterator>\n"
                            "    void ForEach();\n"
                            "public:\n"
                            "    void process();\n"
                            "};\n"
                            "template <typename Type>\n"
                            "void Vector2<Type>::process() {\n"
                            "    ForEach<iterator>();\n"
                            "}\n"
                            "Vector2<string> c;\n";
        const char exp[] = "void ForEach<iterator> ( ) ; "
                           "class Vector2<string> ; "
                           "Vector2<string> c ; "
                           "class Vector2<string> : public Vector { "
                           "template < typename Iterator > "
                           "void ForEach ( ) ; "
                           "public: "
                           "void process ( ) ; "
                           "} ; "
                           "void Vector2<string> :: process ( ) { "
                           "ForEach<iterator> ( ) ; "
                           "} "
                           "void ForEach<iterator> ( ) { "
                           "}";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template94() { // #8927 crash
        const char code[] = "template <typename T>\n"
                            "class Array { };\n"
                            "template<typename T>\n"
                            "Array<T> foo() {};\n"
                            "template <> Array<double> foo<double>() { }\n"
                            "template <> Array<std::complex<float>> foo<std::complex<float>>() { }\n"
                            "template <> Array<float> foo<float>() { }\n"
                            "template < typename T >\n"
                            "Array<T> matmul() {\n"
                            "    return foo<T>( );\n"
                            "}\n"
                            "template Array<std::complex<float>> matmul<std::complex<float>>();\n";
        const char exp[] = "class Array<double> ; "
                           "class Array<std::complex<float>> ; "
                           "class Array<float> ; "
                           "Array<float> foo<float> ( ) ; "
                           "Array<std::complex<float>> foo<std::complex<float>> ( ) ; "
                           "Array<double> foo<double> ( ) ; "
                           "template < typename T > "
                           "Array < T > foo ( ) { } ; "
                           "Array<double> foo<double> ( ) { } "
                           "Array<std::complex<float>> foo<std::complex<float>> ( ) { } "
                           "Array<float> foo<float> ( ) { } "
                           "Array<std::complex<float>> matmul<std::complex<float>> ( ) ; "
                           "Array<std::complex<float>> matmul<std::complex<float>> ( ) { "
                           "return foo<std::complex<float>> ( ) ; "
                           "} "
                           "class Array<double> { } ; "
                           "class Array<std::complex<float>> { } ; "
                           "class Array<float> { } ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template95() { // #7417
        const char code[] = "template <typename T>\n"
                            "T Value = 123;\n"
                            "template<>\n"
                            "int Value<int> = 456;\n"
                            "float f = Value<float>;\n"
                            "int i = Value<int>;\n";
        const char exp[] = "float Value<float> ; Value<float> = 123 ; "
                           "int Value<int> ; Value<int> = 456 ; "
                           "float f ; f = Value<float> ; "
                           "int i ; i = Value<int> ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template96() { // #7854
        {
            const char code[] = "template<unsigned int n>\n"
                                "  constexpr long fib = fib<n-1> + fib<n-2>;\n"
                                "template<>\n"
                                "  constexpr long fib<0> = 0;\n"
                                "template<>\n"
                                "  constexpr long fib<1> = 1;\n"
                                "long f0 = fib<0>;\n"
                                "long f1 = fib<1>;\n"
                                "long f2 = fib<2>;\n"
                                "long f3 = fib<3>;\n";
            const char exp[] = "constexpr long fib<2> = fib<1> + fib<0> ; "
                               "constexpr long fib<3> = fib<2> + fib<1> ; "
                               "constexpr long fib<0> = 0 ; "
                               "constexpr long fib<1> = 1 ; "
                               "long f0 ; f0 = fib<0> ; "
                               "long f1 ; f1 = fib<1> ; "
                               "long f2 ; f2 = fib<2> ; "
                               "long f3 ; f3 = fib<3> ;";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            const char code[] = "template<unsigned int n>\n"
                                "  constexpr long fib = fib<n-1> + fib<n-2>;\n"
                                "template<>\n"
                                "  constexpr long fib<0> = 0;\n"
                                "template<>\n"
                                "  constexpr long fib<1> = 1;\n"
                                "long f5 = fib<5>;\n";
            const char exp[] = "constexpr long fib<5> = fib<4> + fib<3> ; "
                               "constexpr long fib<4> = fib<3> + fib<2> ; "
                               "constexpr long fib<3> = fib<2> + fib<1> ; "
                               "constexpr long fib<2> = fib<1> + fib<0> ; "
                               "constexpr long fib<0> = 0 ; "
                               "constexpr long fib<1> = 1 ; "
                               "long f5 ; f5 = fib<5> ;";
            ASSERT_EQUALS(exp, tok(code));
        }
    }

    void template97() {
        const char code[] ="namespace NS1 {\n"
                            "    namespace NS2 {\n"
                            "        namespace NS3 {\n"
                            "            namespace NS4 {\n"
                            "                template<class T>\n"
                            "                class Fred {\n"
                            "                    T * t;\n"
                            "                public:\n"
                            "                    Fred<T>() : t(nullptr) {}\n"
                            "                };\n"
                            "            }\n"
                            "            using namespace NS4;\n"
                            "            Fred<bool> fred_bool;\n"
                            "            NS4::Fred<char> fred_char;\n"
                            "        }\n"
                            "        using namespace NS3;\n"
                            "        NS4::Fred<short> fred_short;\n"
                            "        using namespace NS3::NS4;\n"
                            "        Fred<int> fred_int;\n"
                            "        NS3::NS4::Fred<long> fred_long;\n"
                            "        NS2::NS3::NS4::Fred<float> fred_float;\n"
                            "        NS1::NS2::NS3::NS4::Fred<double> fred_double;\n"
                            "    }\n"
                            "    using namespace NS2;\n"
                            "    NS3::NS4::Fred<float> fred_float1;\n"
                            "    NS2::NS3::NS4::Fred<double> fred_double1;\n"
                            "}\n"
                            "using namespace NS1::NS2::NS3::NS4;\n"
                            "Fred<bool> fred_bool1;\n"
                            "NS1::NS2::NS3::NS4::Fred<int> fred_int1;\n";
        const char exp[] = "namespace NS1 { "
                           "namespace NS2 { "
                           "namespace NS3 { "
                           "namespace NS4 { "
                           "class Fred<bool> ; "
                           "class Fred<char> ; "
                           "class Fred<short> ; "
                           "class Fred<int> ; "
                           "class Fred<long> ; "
                           "class Fred<float> ; "
                           "class Fred<double> ; "
                           "} "
                           "using namespace NS4 ; "
                           "NS4 :: Fred<bool> fred_bool ; "
                           "NS4 :: Fred<char> fred_char ; "
                           "} "
                           "using namespace NS3 ; "
                           "NS3 :: NS4 :: Fred<short> fred_short ; "
                           "using namespace NS3 :: NS4 ; "
                           "NS3 :: NS4 :: Fred<int> fred_int ; "
                           "NS3 :: NS4 :: Fred<long> fred_long ; "
                           "NS2 :: NS3 :: NS4 :: Fred<float> fred_float ; "
                           "NS1 :: NS2 :: NS3 :: NS4 :: Fred<double> fred_double ; "
                           "} "
                           "using namespace NS2 ; "
                           "NS2 :: NS3 :: NS4 :: Fred<float> fred_float1 ; "
                           "NS2 :: NS3 :: NS4 :: Fred<double> fred_double1 ; "
                           "} "
                           "using namespace NS1 :: NS2 :: NS3 :: NS4 ; "
                           "NS1 :: NS2 :: NS3 :: NS4 :: Fred<bool> fred_bool1 ; "
                           "NS1 :: NS2 :: NS3 :: NS4 :: Fred<int> fred_int1 ; "
                           "class NS1 :: NS2 :: NS3 :: NS4 :: Fred<bool> { "
                           "bool * t ; "
                           "public: "
                           "Fred<bool> ( ) : t ( nullptr ) { } "
                           "} ; "
                           "class NS1 :: NS2 :: NS3 :: NS4 :: Fred<char> { "
                           "char * t ; "
                           "public: "
                           "Fred<char> ( ) : t ( nullptr ) { } "
                           "} ; "
                           "class NS1 :: NS2 :: NS3 :: NS4 :: Fred<short> { "
                           "short * t ; "
                           "public: "
                           "Fred<short> ( ) : t ( nullptr ) { } "
                           "} ; "
                           "class NS1 :: NS2 :: NS3 :: NS4 :: Fred<int> { "
                           "int * t ; "
                           "public: "
                           "Fred<int> ( ) : t ( nullptr ) { } "
                           "} ; "
                           "class NS1 :: NS2 :: NS3 :: NS4 :: Fred<long> { "
                           "long * t ; "
                           "public: "
                           "Fred<long> ( ) : t ( nullptr ) { } "
                           "} ; "
                           "class NS1 :: NS2 :: NS3 :: NS4 :: Fred<float> { "
                           "float * t ; "
                           "public: "
                           "Fred<float> ( ) : t ( nullptr ) { } "
                           "} ; "
                           "class NS1 :: NS2 :: NS3 :: NS4 :: Fred<double> { "
                           "double * t ; "
                           "public: "
                           "Fred<double> ( ) : t ( nullptr ) { } "
                           "} ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template98() { // #8959
        const char code[] = "template <typename T>\n"
                            "using unique_ptr_with_deleter = std::unique_ptr<T, std::function<void(T*)>>;\n"
                            "class A {};\n"
                            "static void func() {\n"
                            "    unique_ptr_with_deleter<A> tmp(new A(), [](A* a) {\n"
                            "        delete a;\n"
                            "    });\n"
                            "}\n";
        const char exp[] = "class A { } ; "
                           "static void func ( ) { "
                           "std :: unique_ptr < A , std :: function < void ( A * ) > > tmp ( new A ( ) , [ ] ( A * a ) { "
                           "delete a ; "
                           "} ) ; "
                           "}";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template99() { // #8960
        const char code[] = "template <typename T>\n"
                            "class Base {\n"
                            "public:\n"
                            "    using ArrayType = std::vector<Base<T>>;\n"
                            "};\n"
                            "using A = Base<int>;\n"
                            "static A::ArrayType array;\n";
        const char exp[] = "class Base<int> ; "
                           "static std :: vector < Base<int> > array ; "
                           "class Base<int> { "
                           "public: "
                           "} ;";

        ASSERT_EQUALS(exp, tok(code));
    }

    void template100() { // #8967
        const char code[] = "enum class Device { I2C0, I2C1 };\n"
                            "template <Device D>\n"
                            "const char* deviceFile;\n"
                            "template <>\n"
                            "const char* deviceFile<Device::I2C0> = \"/tmp/i2c-0\";\n";

        const char exp[] = "enum class Device { I2C0 , I2C1 } ; "
                           "template < Device D > "
                           "const char * deviceFile ; "
                           "const char * deviceFile<Device::I2C0> ; deviceFile<Device::I2C0> = \"/tmp/i2c-0\" ;";

        ASSERT_EQUALS(exp, tok(code));
    }

    void template101() { // #8968
        const char code[] = "class A {\n"
                            "public:\n"
                            "    using ArrayType = std::vector<int>;\n"
                            "    void func(typename ArrayType::size_type i) {\n"
                            "    }\n"
                            "};\n";

        const char exp[] = "class A { "
                           "public: "
                           "void func ( std :: vector < int > :: size_type i ) { "
                           "} "
                           "} ;";

        ASSERT_EQUALS(exp, tok(code));
        ASSERT_EQUALS("", errout_str());
    }

    void template102() { // #9005
        const char code[] = "namespace ns {\n"
                            "template <class T>\n"
                            "struct is_floating_point\n"
                            ": std::integral_constant<bool, std::is_floating_point<T>::value || true>\n"
                            "{};\n"
                            "}\n"
                            "void f() {\n"
                            "    if(std::is_floating_point<float>::value) {}\n"
                            "}\n";
        const char exp[] = "namespace ns { "
                           "template < class T > "
                           "struct is_floating_point "
                           ": std :: integral_constant < bool , std :: is_floating_point < T > :: value || true > "
                           "{ } ; "
                           "} "
                           "void f ( ) { "
                           "if ( std :: is_floating_point < float > :: value ) { } "
                           "}";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template103() {
        const char code[] = "namespace sample {\n"
                            "  template <typename T>\n"
                            "  class Sample {\n"
                            "  public:\n"
                            "    T function(T t);\n"
                            "  };\n"
                            "  template <typename T>\n"
                            "  T Sample<T>::function(T t) {\n"
                            "    return t;\n"
                            "  }\n"
                            "}\n"
                            "sample::Sample<int> s1;\n";
        const char exp[] = "namespace sample { "
                           "class Sample<int> ; "
                           "} "
                           "sample :: Sample<int> s1 ; "
                           "class sample :: Sample<int> { "
                           "public: "
                           "int function ( int t ) ; "
                           "} ; "
                           "int sample :: Sample<int> :: function ( int t ) { "
                           "return t ; "
                           "}";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template104() { // #9021
        const char code[] = "template < int i >\n"
                            "auto key ( ) { return hana :: test :: ct_eq < i > { } ; }\n"
                            "template < int i >\n"
                            "auto val ( ) { return hana :: test :: ct_eq < - i > { } ; }\n"
                            "template < int i , int j >\n"
                            "auto p ( ) { return :: minimal_product ( key < i > ( ) , val < j > ( ) ) ; }\n"
                            "int main ( ) {\n"
                            "    BOOST_HANA_CONSTANT_CHECK ( hana :: equal (\n"
                            "        hana :: at_key ( hana :: make_map ( p < 0 , 0 > ( ) ) , key < 0 > ( ) ) ,\n"
                            "        val < 0 > ( ) ) ) ;\n"
                            "}\n";
        const char exp[] = "auto key<0> ( ) ; "
                           "auto val<0> ( ) ; "
                           "auto p<0,0> ( ) ; "
                           "int main ( ) { "
                           "BOOST_HANA_CONSTANT_CHECK ( hana :: equal ( "
                           "hana :: at_key ( hana :: make_map ( p<0,0> ( ) ) , key<0> ( ) ) , "
                           "val<0> ( ) ) ) ; "
                           "} "
                           "auto p<0,0> ( ) { return :: minimal_product ( key<0> ( ) , val<0> ( ) ) ; } "
                           "auto val<0> ( ) { return hana :: test :: ct_eq < - 0 > { } ; } "
                           "auto key<0> ( ) { return hana :: test :: ct_eq < 0 > { } ; }";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template105() { // #9076
        const char code[] = "template <template <typename> class TOUT> class ObjectCache;\n"
                            "template <template <typename> class TOUT>\n"
                            "class ObjectCache { };\n"
                            "template <typename T> class Fred {};\n"
                            "ObjectCache<Fred> _cache;\n";
        const char exp[] = "class ObjectCache<Fred> ; "
                           "template < typename T > class Fred { } ; "
                           "ObjectCache<Fred> _cache ; class ObjectCache<Fred> { } ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template106() {
        const char code[] = "template<class T, class U> class A {\n"
                            "public:\n"
                            "   int x;\n"
                            "};\n"
                            "template<template<class T, class U> class V> class B {\n"
                            "   V<char, char> i;\n"
                            "};\n"
                            "B<A> c;\n";
        const char exp[] = "class A<char,char> ; "
                           "class B<A> ; "
                           "B<A> c ; "
                           "class B<A> { "
                           "A<char,char> i ; "
                           "} ; class A<char,char> { "
                           "public: "
                           "int x ; "
                           "} ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template107() { // #8663
        const char code[] = "template <class T1, class T2>\n"
                            "void f() {\n"
                            "  using T3 = typename T1::template T3<T2>;\n"
                            "  T3 t;\n"
                            "}\n"
                            "struct C3 {\n"
                            "  template <typename T>\n"
                            "  class T3\n"
                            "  {};\n"
                            "};\n"
                            "void foo() {\n"
                            "  f<C3, long>();\n"
                            "}\n";
        const char exp[] = "void f<C3,long> ( ) ; "
                           "struct C3 { "
                           "class T3<long> ; "
                           "} ; "
                           "void foo ( ) { "
                           "f<C3,long> ( ) ; "
                           "} "
                           "void f<C3,long> ( ) { "
                           "C3 :: T3<long> t ; "
                           "} "
                           "class C3 :: T3<long> { } ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template108() { // #9109
        {
            const char code[] = "template <typename> struct a;\n"
                                "template <typename> struct b {};\n"
                                "template <typename> struct c;\n"
                                "template <typename d> struct e {\n"
                                "  using f = a<b<typename c<d>::g>>;\n"
                                "  bool h = f::h;\n"
                                "};\n"
                                "struct i {\n"
                                "  e<int> j();\n"
                                "};\n";
            const char exp[] = "template < typename > struct a ; "
                               "struct b<c<int>::g> ; "
                               "template < typename > struct c ; "
                               "struct e<int> ; "
                               "struct i { e<int> j ( ) ; "
                               "} ; "
                               "struct e<int> { bool h ; "
                               "h = a < b<c<int>::g> > :: h ; "
                               "} ; "
                               "struct b<c<int>::g> { } ;";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            const char code[] = "namespace {\n"
                                "template <typename> struct a;\n"
                                "template <typename> struct b {};\n"
                                "}\n"
                                "namespace {\n"
                                "template <typename> struct c;\n"
                                "template <typename d> struct e {\n"
                                "  using f = a<b<typename c<d>::g>>;\n"
                                "  bool h = f::h;\n"
                                "};\n"
                                "template <typename i> using j = typename e<i>::g;\n"
                                "}\n";
            const char exp[] = "namespace { "
                               "template < typename > struct a ; "
                               "template < typename > struct b { } ; "
                               "} "
                               "namespace { "
                               "template < typename > struct c ; "
                               "template < typename d > struct e { "
                               "using f = a < b < c < d > :: g > > ; "
                               "bool h ; h = f :: h ; "
                               "} ; "
                               "template < typename i > using j = typename e < i > :: g ; "
                               "}";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            const char code[] = "namespace {\n"
                                "template <typename> struct a;\n"
                                "template <typename> struct b {};\n"
                                "}\n"
                                "namespace {\n"
                                "template <typename> struct c;\n"
                                "template <typename d> struct e {\n"
                                "  using f = a<b<typename c<d>::g>>;\n"
                                "  bool h = f::h;\n"
                                "};\n"
                                "template <typename i> using j = typename e<i>::g;\n"
                                "}\n"
                                "j<int> foo;\n";
            const char exp[] = "namespace { "
                               "template < typename > struct a ; "
                               "struct b<c<int>::g> ; "
                               "} "
                               "namespace { "
                               "template < typename > struct c ; "
                               "struct e<int> ; "
                               "} "
                               "e<int> :: g foo ; "
                               "struct e<int> { "
                               "bool h ; h = a < b<c<int>::g> > :: h ; "
                               "} ; "
                               "struct b<c<int>::g> { } ;";
            ASSERT_EQUALS(exp, tok(code));
        }
    }

    void template109() { // #9144
        {
            const char code[] = "namespace a {\n"
                                "template <typename b, bool = __is_empty(b) && __is_final(b)> struct c;\n"
                                "}\n"
                                "template <typename...> struct e {};\n"
                                "static_assert(sizeof(e<>) == sizeof(e<c<int>, c<int>, int>), \"\");\n";
            const char exp[] = "namespace a { "
                               "template < typename b , bool > struct c ; "
                               "} "
                               "struct e<> ; "
                               "struct e<c<int>,c<int>,int> ; "
                               "static_assert ( sizeof ( e<> ) == sizeof ( e<c<int>,c<int>,int> ) , \"\" ) ; "
                               "struct e<> { } ; "
                               "struct e<c<int>,c<int>,int> { } ;";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            const char code[] = "namespace a {\n"
                                "template <typename b, bool = __is_empty(b) && __is_final(b)> struct c;\n"
                                "}\n"
                                "template <typename...> struct e {};\n"
                                "static_assert(sizeof(e<>) == sizeof(e<a::c<int>, a::c<int>, int>), \"\");\n";
            const char exp[] = "namespace a { "
                               "template < typename b , bool > struct c ; "
                               "} "
                               "struct e<> ; "
                               "struct e<a::c<int,std::is_empty<int>{}&&std::is_final<int>{}>,a::c<int,std::is_empty<int>{}&&std::is_final<int>{}>,int> ; "
                               "static_assert ( sizeof ( e<> ) == sizeof ( e<a::c<int,std::is_empty<int>{}&&std::is_final<int>{}>,a::c<int,std::is_empty<int>{}&&std::is_final<int>{}>,int> ) , \"\" ) ; "
                               "struct e<> { } ; "
                               "struct e<a::c<int,std::is_empty<int>{}&&std::is_final<int>{}>,a::c<int,std::is_empty<int>{}&&std::is_final<int>{}>,int> { } ;";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            const char code[] = "template <typename b, bool = __is_empty(b) && __is_final(b)> struct c;\n"
                                "template <typename...> struct e {};\n"
                                "static_assert(sizeof(e<>) == sizeof(e<c<int>, c<int>, int>), \"\");\n";
            const char exp[] = "template < typename b , bool > struct c ; "
                               "struct e<> ; "
                               "struct e<c<int,std::is_empty<int>{}&&std::is_final<int>{}>,c<int,std::is_empty<int>{}&&std::is_final<int>{}>,int> ; "
                               "static_assert ( sizeof ( e<> ) == sizeof ( e<c<int,std::is_empty<int>{}&&std::is_final<int>{}>,c<int,std::is_empty<int>{}&&std::is_final<int>{}>,int> ) , \"\" ) ; "
                               "struct e<> { } ; "
                               "struct e<c<int,std::is_empty<int>{}&&std::is_final<int>{}>,c<int,std::is_empty<int>{}&&std::is_final<int>{}>,int> { } ;";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            const char code[] = "template <typename b, bool = __is_empty(b) && __is_final(b)> struct c{};\n"
                                "c<int> cc;\n";
            const char exp[] = "struct c<int,std::is_empty<int>{}&&std::is_final<int>{}> ; "
                               "c<int,std::is_empty<int>{}&&std::is_final<int>{}> cc ; "
                               "struct c<int,std::is_empty<int>{}&&std::is_final<int>{}> { } ;";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            const char code[] = "template <typename b, bool = unknown1(b) && unknown2(b)> struct c{};\n"
                                "c<int> cc;\n";
            const char exp[] = "struct c<int,unknown1(int)&&unknown2(int)> ; "
                               "c<int,unknown1(int)&&unknown2(int)> cc ; "
                               "struct c<int,unknown1(int)&&unknown2(int)> { } ;";
            ASSERT_EQUALS(exp, tok(code));
        }
    }

    void template110() {
        const char code[] = "template<typename T> using A = int;\n"
                            "template<typename T> using A<T*> = char;\n"
                            "template<> using A<char> = char;\n"
                            "template using A<char> = char;\n"
                            "using A<char> = char;\n";
        const char exp[] = "template < typename T > using A = int ; "
                           "template < typename T > using A < T * > = char ; "
                           "template < > using A < char > = char ; "
                           "template using A < char > = char ; "
                           "using A < char > = char ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template111() { // crash
        const char code[] = "template<typename T, typename U> struct pair;\n"
                            "template<typename T> using cell = pair<T*, cell<T>*>;\n";
        const char exp[] = "template < typename T , typename U > struct pair ; "
                           "template < typename T > using cell = pair < T * , cell < T > * > ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template112() { // #9146 syntax error
        const char code[] = "template <int> struct a;\n"
                            "template <class, class b> using c = typename a<int{b::d}>::e;\n"
                            "template <class> struct f;\n"
                            "template <class b> using g = typename f<c<int, b>>::e;\n";
        const char exp[] = "template < int > struct a ; "
                           "template < class , class b > using c = typename a < int { b :: d } > :: e ; "
                           "template < class > struct f ; "
                           "template < class b > using g = typename f < c < int , b > > :: e ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template113() {
        {
            const char code[] = "template <class> class A { void f(); };\n"
                                "A<int> a;\n";
            const char exp[] = "class A<int> ; "
                               "A<int> a ; "
                               "class A<int> { void f ( ) ; } ;";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            const char code[] = "template <struct> struct A { void f(); };\n"
                                "A<int> a;\n";
            const char exp[] = "struct A<int> ; "
                               "A<int> a ; "
                               "struct A<int> { void f ( ) ; } ;";
            ASSERT_EQUALS(exp, tok(code));
        }
    }

    void template114() { // #9155
        {
            const char code[] = "template <typename a, a> struct b {};\n"
                                "template <typename> struct c;\n"
                                "template <typename> struct d : b<bool, std::is_polymorphic<int>{}> {};\n"
                                "template <bool> struct e;\n"
                                "template <typename a> using f = typename e<c<d<a>>::g>::h;\n";
            const char exp[] =  "template < typename a , a > struct b { } ; "
                               "template < typename > struct c ; "
                               "template < typename > struct d : b < bool , std :: is_polymorphic < int > { } > { } ; "
                               "template < bool > struct e ; "
                               "template < typename a > using f = typename e < c < d < a > > :: g > :: h ;";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            const char code[] = "template <typename a, a> struct b;\n"
                                "template <bool, typename> struct c;\n"
                                "template <typename a> struct d : b<bool, std::is_empty<a>{}> {};\n"
                                "template <typename a> using e = typename c<std::is_final<a>{}, d<a>>::f;\n";
            const char exp[] =  "template < typename a , a > struct b ; "
                               "template < bool , typename > struct c ; "
                               "template < typename a > struct d : b < bool , std :: is_empty < a > { } > { } ; "
                               "template < typename a > using e = typename c < std :: is_final < a > { } , d < a > > :: f ;";
            ASSERT_EQUALS(exp, tok(code));
        }
    }

    void template115() { // #9153
        const char code[] = "namespace {\n"
                            "    namespace b {\n"
                            "        template <int c> struct B { using B<c / 2>::d; };\n"
                            "    }\n"
                            "    template <class, class> using e = typename b::B<int{}>;\n"
                            "    namespace b {\n"
                            "        template <class> struct f {};\n"
                            "    }\n"
                            "    template <class c> using g = b::f<e<int, c>>;\n"
                            "}\n"
                            "g<int> g1;\n";
        const char exp[] = "namespace { "
                           "namespace b { "
                           "struct B<0> ; "
                           "} "
                           "namespace b { "
                           "struct f<b::B<0>> ; "
                           "} "
                           "} "
                           "b :: f<b::B<0>> g1 ; struct b :: B<0> { using d = B<0> :: d ; } ; "
                           "struct b :: f<b::B<0>> { } ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template116() { // #9178
        {
            const char code[] = "template <class, class a> auto b() -> decltype(a{}.template b<void(int, int)>);\n"
                                "template <class, class a> auto b() -> decltype(a{}.template b<void(int, int)>){}\n";
            const char exp[] = "template < class , class a > auto b ( ) . decltype ( a { } . template b < void ( int , int ) > ) ; "
                               "template < class , class a > auto b ( ) . decltype ( a { } . template b < void ( int , int ) > ) { }";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            const char code[] = "template <class, class a>\n"
                                "auto b() -> decltype(a{}.template b<void(int, int)>()) {}\n"
                                "struct c {\n"
                                "  template <class> void b();\n"
                                "};\n"
                                "void d() { b<c, c>(); }\n";
            const char exp[] = "auto b<c,c> ( ) . decltype ( c { } . template b < void ( int , int ) > ( ) ) ; "
                               "struct c { "
                               "template < class > void b ( ) ; "
                               "} ; "
                               "void d ( ) { b<c,c> ( ) ; } "
                               "auto b<c,c> ( ) . decltype ( c { } . template b < void ( int , int ) > ( ) ) { }";
            ASSERT_EQUALS(exp, tok(code));
        }
    }

    void template117() {
        const char code[] = "template<typename T = void> struct X {};\n"
                            "X<X<>> x;\n";
        const char exp[] = "struct X<void> ; "
                           "struct X<X<void>> ; "
                           "X<X<void>> x ; "
                           "struct X<void> { } ; "
                           "struct X<X<void>> { } ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template118() {
        const char code[] = "template<int> struct S { void f(int i); };\n"
                            "S<1> s;\n";
        const char exp[] = "struct S<1> ; "
                           "S<1> s ; struct S<1> { "
                           "void f ( int i ) ; "
                           "} ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template119() { // #9186
        {
            const char code[] = "template <typename T>\n"
                                "constexpr auto func = [](auto x){ return T(x);};\n"
                                "template <typename T>\n"
                                "constexpr auto funcBraced = [](auto x){ return T{x};};\n"
                                "double f(int x) { return func<double>(x); }\n"
                                "double fBraced(int x) { return funcBraced<int>(x); }\n";
            const char exp[] = "constexpr auto func<double> = [ ] ( auto x ) { return double ( x ) ; } ; "
                               "constexpr auto funcBraced<int> = [ ] ( auto x ) { return int { x } ; } ; "
                               "double f ( int x ) { return func<double> ( x ) ; } "
                               "double fBraced ( int x ) { return funcBraced<int> ( x ) ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            const char code[] = "template <typename T>\n"
                                "constexpr auto func = [](auto x){ return T(x);};\n"
                                "void foo() {\n"
                                "    func<int>(x);\n"
                                "    func<double>(x);\n"
                                "}\n";
            const char exp[] = "constexpr auto func<int> = [ ] ( auto x ) { return int ( x ) ; } ; "
                               "constexpr auto func<double> = [ ] ( auto x ) { return double ( x ) ; } ; "
                               "void foo ( ) { "
                               "func<int> ( x ) ; "
                               "func<double> ( x ) ; "
                               "}";
            ASSERT_EQUALS(exp, tok(code));
        }
    }

    void template120() {
        const char code[] = "template<typename Tuple>\n"
                            "struct lambda_context {\n"
                            "    template<typename Sig> struct result;\n"
                            "    template<typename This, typename I>\n"
                            "    struct result<This(terminal, placeholder)> : at<Tuple, I> {};\n"
                            "};\n"
                            "template<typename T>\n"
                            "struct lambda {\n"
                            "    template<typename Sig> struct result;\n"
                            "    template<typename This>\n"
                            "    struct result<This()> : lambda_context<tuple<> > {};\n"
                            "};\n"
                            "lambda<int> l;\n";
        const char exp[] = "template < typename Tuple > "
                           "struct lambda_context { "
                           "template < typename Sig > struct result ; "
                           "template < typename This , typename I > "
                           "struct result < This ( terminal , placeholder ) > : at < Tuple , I > { } ; "
                           "} ; "
                           "struct lambda<int> ; "
                           "lambda<int> l ; struct lambda<int> { "
                           "template < typename Sig > struct result ; "
                           "template < typename This > "
                           "struct result < This ( ) > : lambda_context < tuple < > > { } ; "
                           "} ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template121() { // #9193
        const char code[] = "template <class VALUE_T, class LIST_T = std::list<VALUE_T>>\n"
                            "class TestList { };\n"
                            "TestList<std::shared_ptr<int>> m_test;\n";
        const char exp[] = "class TestList<std::shared_ptr<int>,std::list<std::shared_ptr<int>>> ; "
                           "TestList<std::shared_ptr<int>,std::list<std::shared_ptr<int>>> m_test ; "
                           "class TestList<std::shared_ptr<int>,std::list<std::shared_ptr<int>>> { } ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template122() { // #9147
        const char code[] = "template <class...> struct a;\n"
                            "namespace {\n"
                            "template <class, class> struct b;\n"
                            "template <template <class> class c, class... f, template <class...> class d>\n"
                            "struct b<c<f...>, d<>>;\n"
                            "}\n"
                            "void e() { using c = a<>; }\n";
        const char exp[] = "template < class ... > struct a ; "
                           "namespace { "
                           "template < class , class > struct b ; "
                           "template < template < class > class c , class ... f , template < class ... > class d > "
                           "struct b < c < f ... > , d < > > ; "
                           "} "
                           "void e ( ) { }";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template123() { // #9183
        const char code[] = "template <class...> struct a;\n"
                            "namespace {\n"
                            "template <class, class, class, class>\n"
                            "struct b;\n"
                            "template <template <class> class c, class... d, template <class> class e, class... f>\n"
                            "struct b<c<d...>, e<f...>>;\n"
                            "}\n"
                            "void fn1() {\n"
                            "  using c = a<>;\n"
                            "  using e = a<>;\n"
                            "}\n";
        const char exp[] = "template < class ... > struct a ; "
                           "namespace { "
                           "template < class , class , class , class > "
                           "struct b ; "
                           "template < template < class > class c , class ... d , template < class > class e , class ... f > "
                           "struct b < c < d ... > , e < f ... > > ; "
                           "} "
                           "void fn1 ( ) { "
                           "}";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template124() { // #9197
        const char code[] = "template <bool> struct a;\n"
                            "template <bool b> using c = typename a<b>::d;\n"
                            "template <typename> struct e;\n"
                            "template <typename> struct h {\n"
                            "  template <typename... f, c<h<e<typename f::d...>>::g>> void i();\n"
                            "};\n";
        const char exp[] = "template < bool > struct a ; "
                           "template < bool b > using c = typename a < b > :: d ; "
                           "template < typename > struct e ; "
                           "template < typename > struct h { "
                           "template < typename ... f , c < h < e < typename f :: d ... > > :: g > > void i ( ) ; "
                           "} ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template125() {
        ASSERT_THROW_INTERNAL(tok("template<int M, int N>\n"
                                  "class GCD {\n"
                                  "public:\n"
                                  "  enum { val = (N == 0) ? M : GCD<N, M % N>::val };\n"
                                  "};\n"
                                  "int main() {\n"
                                  "  GCD< 1, 0 >::val;\n"
                                  "}\n"), INSTANTIATION);
    }

    void template126() { // #9217
        const char code[] = "template <typename b> using d = a<b>;\n"
                            "static_assert(i<d<l<b>>>{}, \"\");\n";
        const char exp[] = "static_assert ( i < a < l < b > > > { } , \"\" ) ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template127() { // #9225
        {
            const char code[] = "template <typename> struct a {\n"
                                "  template <typename b> constexpr decltype(auto) operator()(b &&) const;\n"
                                "};\n"
                                "a<int> c;\n"
                                "template <typename d>\n"
                                "template <typename b>\n"
                                "constexpr decltype(auto) a<d>::operator()(b &&) const {}\n";
            const char exp[] = "struct a<int> ; "
                               "a<int> c ; "
                               "template < typename d > "
                               "template < typename b > "
                               "constexpr decltype ( auto ) a < d > :: operator() ( b && ) const { } "
                               "struct a<int> { "
                               "template < typename b > constexpr decltype ( auto ) operator() ( b && ) const ; "
                               "} ;";
            const char act[] = "struct a<int> ; "
                               "a<int> c ; "
                               "template < typename d > "
                               "template < typename b > "
                               "constexpr decltype ( auto ) a < d > :: operator() ( b && ) const { } "
                               "struct a<int> { "
                               "template < typename b > constexpr decltype ( auto ) operator() ( b && ) const ; "
                               "} ; "
                               "constexpr decltype ( auto ) a<int> :: operator() ( b && ) const { }";
            TODO_ASSERT_EQUALS(exp, act, tok(code));
        }
        {
            const char code[] = "template <typename> struct a {\n"
                                "  template <typename b> static void foo();\n"
                                "};\n"
                                "a<int> c;\n"
                                "template <typename d>\n"
                                "template <typename b>\n"
                                "void a<d>::foo() {}\n"
                                "void bar() { a<int>::foo<char>(); }\n";
            const char exp[] = "struct a<int> ; "
                               "a<int> c ; "
                               "template < typename d > "
                               "template < typename b > "
                               "void a < d > :: foo ( ) { } "
                               "void bar ( ) { a<int> :: foo < char > ( ) ; } "
                               "struct a<int> { "
                               "template < typename b > static void foo ( ) ; "
                               "static void foo<char> ( ) ; "
                               "} ; "
                               "void a<int> :: foo<char> ( ) { }";
            const char act[] = "struct a<int> ; "
                               "a<int> c ; "
                               "template < typename d > "
                               "template < typename b > "
                               "void a < d > :: foo ( ) { } "
                               "void bar ( ) { a<int> :: foo < char > ( ) ; } "
                               "struct a<int> { "
                               "template < typename b > static void foo ( ) ; "
                               "} ; "
                               "void a<int> :: foo ( ) { }";
            TODO_ASSERT_EQUALS(exp, act, tok(code));
        }
        {
            const char code[] = "template <typename> struct a {\n"
                                "  template <typename b> static void foo();\n"
                                "};\n"
                                "template <typename d>\n"
                                "template <typename b>\n"
                                "void a<d>::foo() {}\n"
                                "void bar() { a<int>::foo<char>(); }\n";
            const char exp[] = "struct a<int> ; "
                               "template < typename d > "
                               "template < typename b > "
                               "void a < d > :: foo ( ) { } "
                               "void bar ( ) { a<int> :: foo < char > ( ) ; } "
                               "struct a<int> { "
                               "static void foo<char> ( ) ; "
                               "} ; "
                               "void a<int> :: foo<char> ( ) { }";
            const char act[] = "struct a<int> ; "
                               "template < typename d > "
                               "template < typename b > "
                               "void a < d > :: foo ( ) { } "
                               "void bar ( ) { a<int> :: foo < char > ( ) ; } "
                               "struct a<int> { "
                               "template < typename b > static void foo ( ) ; "
                               "} ; "
                               "void a<int> :: foo ( ) { }";
            TODO_ASSERT_EQUALS(exp, act, tok(code));
        }
    }

    void template128() { // #9224
        const char code[] = "template <typename> struct a { };\n"
                            "template <typename j> void h() { k.h<a<j>>; }\n"
                            "void foo() { h<int>(); }\n";
        const char exp[] = "struct a<int> ; "
                           "void h<int> ( ) ; "
                           "void foo ( ) { h<int> ( ) ; } "
                           "void h<int> ( ) { k . h < a<int> > ; } "
                           "struct a<int> { } ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template129() {
        const char code[] = "class LuaContext {\n"
                            "public:\n"
                            "  template <typename TFunctionType, typename TType>\n"
                            "  void registerFunction(TType fn) { }\n"
                            "};\n"
                            "void setupLuaBindingsDNSQuestion() {\n"
                            "  g_lua.registerFunction<void (DNSQuestion ::*)(std ::string, std ::string)>();\n"
                            "}\n";
        const char exp[] = "class LuaContext { "
                           "public: "
                           "template < typename TFunctionType , typename TType > "
                           "void registerFunction ( TType fn ) { } "
                           "} ; "
                           "void setupLuaBindingsDNSQuestion ( ) { "
                           "g_lua . registerFunction < void ( DNSQuestion :: * ) ( std :: string , std :: string ) > ( ) ; "
                           "}";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template130() { // #9246
        const char code[] = "template <typename...> using a = int;\n"
                            "template <typename, typename> using b = a<>;\n"
                            "template <typename, typename> void c();\n"
                            "template <typename d, typename> void e() { c<b<d, int>, int>; }\n"
                            "void f() { e<int(int, ...), int>(); }\n";
        const char exp[] = "template < typename , typename > void c ( ) ; "
                           "void e<int(int,...),int> ( ) ; "
                           "void f ( ) { e<int(int,...),int> ( ) ; } "
                           "void e<int(int,...),int> ( ) { c < int , int > ; }";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template131() { // #9249
        {
            const char code[] = "template <long a, bool = 0 == a> struct b {};\n"
                                "b<1> b1;\n";
            const char exp[] = "struct b<1,false> ; "
                               "b<1,false> b1 ; "
                               "struct b<1,false> { } ;";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            const char code[] = "template <long a, bool = 0 != a> struct b {};\n"
                                "b<1> b1;\n";
            const char exp[] = "struct b<1,true> ; "
                               "b<1,true> b1 ; "
                               "struct b<1,true> { } ;";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            const char code[] = "template <long a, bool = a < 0> struct b {};\n"
                                "b<1> b1;\n";
            const char exp[] = "struct b<1,false> ; "
                               "b<1,false> b1 ; "
                               "struct b<1,false> { } ;";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            const char code[] = "template <long a, bool = 0 < a> struct b {};\n"
                                "b<1> b1;\n";
            const char exp[] = "struct b<1,true> ; "
                               "b<1,true> b1 ; "
                               "struct b<1,true> { } ;";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            const char code[] = "template <long a, bool = 0 <= a> struct b {};\n"
                                "b<1> b1;\n";
            const char exp[] = "struct b<1,true> ; "
                               "b<1,true> b1 ; "
                               "struct b<1,true> { } ;";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            const char code[] = "template <long a, bool = a >= 0> struct b {};\n"
                                "b<1> b1;\n";
            const char exp[] = "struct b<1,true> ; "
                               "b<1,true> b1 ; "
                               "struct b<1,true> { } ;";
            ASSERT_EQUALS(exp, tok(code));
        }
    }

    void template132() { // #9250
        const char code[] = "struct TrueFalse {\n"
                            "  static constexpr bool v() { return true; }\n"
                            "};\n"
                            "int global;\n"
                            "template<typename T> int foo() {\n"
                            "  __transaction_atomic noexcept(T::v()) { global += 1; }\n"
                            "  return __transaction_atomic noexcept(T::v()) (global + 2);\n"
                            "}\n"
                            "int f1() {\n"
                            "  return foo<TrueFalse>();\n"
                            "}\n";
        const char exp[] = "struct TrueFalse { "
                           "static constexpr bool v ( ) { return true ; } "
                           "} ; "
                           "int global ; "
                           "int foo<TrueFalse> ( ) ; "
                           "int f1 ( ) { "
                           "return foo<TrueFalse> ( ) ; "
                           "} "
                           "int foo<TrueFalse> ( ) { "
                           "__transaction_atomic noexcept ( TrueFalse :: v ( ) ) { global += 1 ; } "
                           "return __transaction_atomic noexcept ( TrueFalse :: v ( ) ) ( global + 2 ) ; "
                           "}";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template133() {
        const char code[] = "template <typename a> struct bar {\n"
                            "  template <typename b> static bar foo(const bar<b> &c) {\n"
                            "    return bar();\n"
                            "  }\n"
                            "};\n"
                            "bar<short> bs;\n"
                            "bar<std::array<int,4>> ba;\n"
                            "bar<short> b1 = bar<short>::foo<std::array<int,4>>(ba);\n"
                            "bar<std::array<int,4>> b2 = bar<std::array<int,4>>::foo<short>(bs);\n";
        const char act[] = "struct bar<short> ; struct bar<std::array<int,4>> ; "
                           "bar<short> bs ; "
                           "bar<std::array<int,4>> ba ; "
                           "bar<short> b1 ; b1 = bar<short> :: foo<std::array<int,4>> ( ba ) ; "
                           "bar<std::array<int,4>> b2 ; b2 = bar<std::array<int,4>> :: foo<short> ( bs ) ; "
                           "struct bar<short> { "
                           "static bar<short> foo<std::array<int,4>> ( const bar < std :: array < int , 4 > > & c ) ; "
                           "} ; "
                           "struct bar<std::array<int,4>> { "
                           "static bar<std::array<int,4>> foo<short> ( const bar < short > & c ) ; "
                           "} ; "
                           "bar<std::array<int,4>> bar<std::array<int,4>> :: foo<short> ( const bar < short > & c ) { "
                           "return bar<std::array<int,4>> ( ) ; "
                           "} "
                           "bar<short> bar<short> :: foo<std::array<int,4>> ( const bar < std :: array < int , 4 > > & c ) { "
                           "return bar<short> ( ) ; "
                           "}";
        const char exp[] = "struct bar<short> ; struct bar<std::array<int,4>> ; "
                           "bar<short> bs ; "
                           "bar<std::array<int,4>> ba ; "
                           "bar<short> b1 ; b1 = bar<short> :: foo<std::array<int,4>> ( ba ) ; "
                           "bar<std::array<int,4>> b2 ; b2 = bar<std::array<int,4>> :: foo<short> ( bs ) ; "
                           "struct bar<short> { "
                           "static bar<short> foo<std::array<int,4>> ( const bar<std::array<int,4>> & c ) ; "
                           "} ; "
                           "struct bar<std::array<int,4>> { "
                           "static bar<std::array<int,4>> foo<short> ( const bar<short> & c ) ; "
                           "} ; "
                           "bar<std::array<int,4>> bar<std::array<int,4>> :: foo<short> ( const bar<short> & c ) { "
                           "return bar<std::array<int,4>> ( ) ; "
                           "} "
                           "bar<short> bar<short> :: foo<std::array<int,4>> ( const bar<std::array<int,4>> & c ) { "
                           "return bar<short> ( ) ; "
                           "}";
        TODO_ASSERT_EQUALS(exp, act, tok(code));
    }

    void template134() {
        const char code[] = "template <int a> class e { };\n"
                            "template <int a> class b { e<(c > a ? 1 : 0)> d; };\n"
                            "b<0> b0;\n"
                            "b<1> b1;\n";
        const char exp[] = "class e<(c>0?1:0)> ; class e<(c>1?1:0)> ; "
                           "class b<0> ; class b<1> ; "
                           "b<0> b0 ; "
                           "b<1> b1 ; "
                           "class b<0> { e<(c>0?1:0)> d ; } ; class b<1> { e<(c>1?1:0)> d ; } ; "
                           "class e<(c>0?1:0)> { } ; class e<(c>1?1:0)> { } ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template135() {
        const char code[] = "template <int> struct a { template <int b> void c(a<b>); };\n"
                            "a<2> d;\n";
        const char exp[] = "struct a<2> ; "
                           "a<2> d ; "
                           "struct a<2> { template < int b > void c ( a < b > ) ; } ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template136() { // #9287
        const char code[] = "namespace a {\n"
                            "template <typename> struct b;\n"
                            "template <int> struct c;\n"
                            "template <typename> struct d;\n"
                            "template <typename> struct f;\n"
                            "template <typename> struct g;\n"
                            "template <typename h>\n"
                            "struct i : c<b<f<typename h ::j>>::k && b<g<typename h ::j>>::k> {};\n"
                            "}\n"
                            "namespace hana = a;\n"
                            "using e = int;\n"
                            "void l(hana::d<hana::i<e>>);\n";
        const char exp[] = "namespace a { "
                           "template < typename > struct b ; "
                           "template < int > struct c ; "
                           "template < typename > struct d ; "
                           "template < typename > struct f ; "
                           "template < typename > struct g ; "
                           "struct i<int> ; "
                           "} "
                           "void l ( a :: d < a :: i<int> > ) ; "
                           "struct a :: i<int> : c < b < f < int :: j > > :: k && b < g < int :: j > > :: k > { } ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template137() { // #9288
        const char code[] = "template <bool> struct a;\n"
                            "template <bool b, class> using c = typename a<b>::d;\n"
                            "template <class, template <class> class, class> struct e;\n"
                            "template <class f, class g, class... h>\n"
                            "using i = typename e<f, g::template fn, h...>::d;\n"
                            "template <class... j> struct k : c<sizeof...(j), int>::template fn<j...> {};\n";
        const char exp[] = "template < bool > struct a ; "
                           "template < bool b , class > using c = typename a < b > :: d ; "
                           "template < class , template < class > class , class > struct e ; "
                           "template < class f , class g , class ... h > "
                           "using i = typename e < f , g :: fn , h ... > :: d ; "
                           "template < class ... j > struct k : c < sizeof... ( j ) , int > :: fn < j ... > { } ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template138() {
        {
            const char code[] = "struct inferior {\n"
                                "  using visitor = int;\n"
                                "  template <typename T>\n"
                                "  bool operator()(const T &a, const T &b) const {\n"
                                "    return 1 < b;\n"
                                "  }\n"
                                "};\n"
                                "int main() {\n"
                                "  return 0;\n"
                                "}\n";
            const char exp[] = "struct inferior { "
                               "template < typename T > "
                               "bool operator() ( const T & a , const T & b ) const { "
                               "return 1 < b ; "
                               "} "
                               "} ; "
                               "int main ( ) { "
                               "return 0 ; "
                               "}";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            const char code[] = "struct inferior {\n"
                                "  template <typename T>\n"
                                "  bool operator()(const T &a, const T &b) const {\n"
                                "    return 1 < b;\n"
                                "  }\n"
                                "};\n"
                                "int main() {\n"
                                "  return 0;\n"
                                "}\n";
            const char exp[] = "struct inferior { "
                               "template < typename T > "
                               "bool operator() ( const T & a , const T & b ) const { "
                               "return 1 < b ; "
                               "} "
                               "} ; "
                               "int main ( ) { "
                               "return 0 ; "
                               "}";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            const char code[] = "struct inferior {\n"
                                "  using visitor = int;\n"
                                "  template <typename T>\n"
                                "  bool operator()(const T &a, const T &b) const {\n"
                                "    return a < b;\n"
                                "  }\n"
                                "};\n"
                                "int main() {\n"
                                "  return 0;\n"
                                "}\n";
            const char exp[] = "struct inferior { "
                               "template < typename T > "
                               "bool operator() ( const T & a , const T & b ) const { "
                               "return a < b ; "
                               "} "
                               "} ; "
                               "int main ( ) { "
                               "return 0 ; "
                               "}";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            const char code[] = "struct inferior {\n"
                                "  template <typename T>\n"
                                "  bool operator()(const T &a, const T &b) const {\n"
                                "    return a < b;\n"
                                "  }\n"
                                "};\n"
                                "int main() {\n"
                                "  return 0;\n"
                                "}\n";
            const char exp[] = "struct inferior { "
                               "template < typename T > "
                               "bool operator() ( const T & a , const T & b ) const { "
                               "return a < b ; "
                               "} "
                               "} ; "
                               "int main ( ) { "
                               "return 0 ; "
                               "}";
            ASSERT_EQUALS(exp, tok(code));
        }
    }

    void template139() {
        {
            const char code[] = "template<typename T>\n"
                                "struct Foo {\n"
                                "  template<typename> friend struct Foo;\n"
                                "};\n";
            const char exp[] = "template < typename T > "
                               "struct Foo { "
                               "template < typename > friend struct Foo ; "
                               "} ;";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            const char code[] = "template<typename T>\n"
                                "struct Foo {\n"
                                "  template<typename> friend struct Foo;\n"
                                "} ;\n"
                                "Foo<int> foo;\n";
            const char exp[] = "struct Foo<int> ; "
                               "Foo<int> foo ; "
                               "struct Foo<int> { "
                               "template < typename > friend struct Foo ; "
                               "} ;";
            ASSERT_EQUALS(exp, tok(code));
        }
    }

    void template140() {
        {
            const char code[] = "template <typename> struct a { };\n"
                                "template <typename b> struct d {\n"
                                "    d();\n"
                                "    d(d<a<b>> e);\n"
                                "};\n"
                                "void foo() { d<char> c; }\n";
            const char exp[] = "struct a<char> ; "
                               "struct d<char> ; "
                               "void foo ( ) { d<char> c ; } "
                               "struct d<char> { "
                               "d<char> ( ) ; "
                               "d<char> ( d < a<char> > e ) ; "
                               "} ; "
                               "struct a<char> { } ;";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            const char code[] = "namespace a {\n"
                                "template <typename b> using c = typename b ::d;\n"
                                "template <typename> constexpr bool e() { return false; }\n"
                                "template <typename b> class f { f(f<c<b>>); };\n"
                                "static_assert(!e<f<char>>());\n"
                                "}\n";
            const char exp[] = "namespace a { "
                               "constexpr bool e<f<char>> ( ) ; "
                               "class f<char> ; "
                               "static_assert ( ! e<f<char>> ( ) ) ; } "
                               "class a :: f<char> { f<char> ( a :: f < b :: d > ) ; } ; "
                               "constexpr bool a :: e<f<char>> ( ) { return false ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
    }

    void template141() { // #9337
        const char code[] = "struct a {\n"
                            "  int c;\n"
                            "  template <typename b> void d(b e) const { c < *e; }\n"
                            "};\n";
        const char exp[] = "struct a { "
                           "int c ; "
                           "template < typename b > void d ( b e ) const { c < * e ; } "
                           "} ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template142() { // #9338
        const char code[] = "template <typename...> struct a;\n"
                            "template <typename b, typename c, typename... d> struct a<b c::*, d...> {\n"
                            "  using typename b ::e;\n"
                            "  static_assert(e::f ? sizeof...(d) : sizeof...(d), \"\");\n"
                            "};\n";
        const char exp[] = "template < typename ... > struct a ; "
                           "template < typename b , typename c , typename ... d > struct a < b c :: * , d ... > { "
                           "using e = b :: e ; "
                           "static_assert ( e :: f ? sizeof... ( d ) : sizeof... ( d ) , \"\" ) ; "
                           "} ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template143() {
        const char code[] = "template<int N>\n"
                            "using A1 = struct B1 { static auto constexpr value = N; };\n"
                            "A1<0> a1;\n"
                            "template<class T>\n"
                            "using A2 = struct B2 { void f(T){} };\n"
                            "A2<bool> a2;\n"
                            "template<class T>\n"
                            "using A3 = enum B3 {b = 0};\n"
                            "A3<int> a3;\n";
        const char exp[] = "template < int N > "
                           "using A1 = struct B1 { static auto constexpr value = N ; } ; "
                           "A1 < 0 > a1 ; "
                           "template < class T > "
                           "using A2 = struct B2 { void f ( T ) { } } ; "
                           "A2 < bool > a2 ; "
                           "template < class T > "
                           "using A3 = enum B3 { b = 0 } ; "
                           "A3 < int > a3 ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template144() { // #9046
        const char code[] = "namespace a {\n"
                            "template <typename T, typename enable = void>\n"
                            "struct promote {\n"
                            "  using type = T;\n"
                            "};\n"
                            "template <typename T>\n"
                            "struct promote <T, typename std::enable_if< std::is_integral<T>::value && sizeof(T) < sizeof(int) >::type>{\n"
                            "};\n"
                            "}\n";
        const char exp[] = "namespace a { "
                           "template < typename T , typename enable = void > "
                           "struct promote { "
                           "using type = T ; "
                           "} ; "
                           "template < typename T > "
                           "struct promote < T , std :: enable_if < std :: is_integral < T > :: value && sizeof ( T ) < sizeof ( int ) > :: type > { "
                           "} ; "
                           "}";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template145() { // syntax error
        const char code[] = "template<template<typename, Ts = 0> class ...Cs, Cs<Ts> ...Vs> struct B { };\n";
        const char exp[] = "template < template < typename , Ts = 0 > class ... Cs , Cs < Ts > ... Vs > struct B { } ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template146() { // syntax error
        const char code[] = "template<class T> struct C { };\n"
                            "template<class T, template<class TT_T0, template<class TT_T1> class TT_TT> class TT, class U = TT<int, C> >\n"
                            "struct S {\n"
                            "  void foo(TT<T, C>);\n"
                            "};\n";
        const char exp[] = "template < class T > struct C { } ; "
                           "template < class T , template < class TT_T0 , template < class TT_T1 > class TT_TT > class TT , class U = TT < int , C > > "
                           "struct S { "
                           "void foo ( TT < T , C > ) ; "
                           "} ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template147() { // syntax error
        const char code[] = "template <template <typename> class C, typename X, C<X>*> struct b { };\n";
        const char exp[] = "template < template < typename > class C , typename X , C < X > * > struct b { } ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template148() { // syntax error
        const char code[] = "static_assert(var<S1<11, 100>> == var<S1<199, 23>> / 2\n"
                            "  && var<S1<50, 120>> == var<S1<150, var<S1<10, 10>>>>\n"
                            "  && var<S1<53, 23>> != 222, \"\");\n";
        const char exp[] = "static_assert ( var < S1 < 11 , 100 > > == var < S1 < 199 , 23 > > / 2 "
                           "&& var < S1 < 50 , 120 > > == var < S1 < 150 , var < S1 < 10 , 10 > > > > "
                           "&& var < S1 < 53 , 23 > > != 222 , \"\" ) ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template149() { // unknown macro
        const char code[] = "BEGIN_VERSIONED_NAMESPACE_DECL\n"
                            "template<typename T> class Fred { };\n"
                            "END_VERSIONED_NAMESPACE_DECL\n";
        ASSERT_THROW_INTERNAL_EQUALS(tok(code), UNKNOWN_MACRO, "There is an unknown macro here somewhere. Configuration is required. If BEGIN_VERSIONED_NAMESPACE_DECL is a macro then please configure it.");
    }

    void template150() { // syntax error
        const char code[] = "struct Test {\n"
                            "  template <typename T>\n"
                            "  T &operator[] (T) {}\n"
                            "};\n"
                            "void foo() {\n"
                            "  Test test;\n"
                            "  const string type = test.operator[]<string>(\"type\");\n"
                            "}\n";
        const char exp[] = "struct Test { "
                           "string & operator[]<string> ( string ) ; "
                           "} ; "
                           "void foo ( ) { "
                           "Test test ; "
                           "const string type = test . operator[]<string> ( \"type\" ) ; "
                           "} string & Test :: operator[]<string> ( string ) { }";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template151() { // crash
        {
            const char code[] = "class SimulationComponentGroupGenerator {\n"
                                "  std::list<int, std::allocator<int>> build() const;\n"
                                "};\n"
                                "template <\n"
                                "  class obj_type,\n"
                                "  template<class> class allocator = std::allocator,\n"
                                "  template<class, class> class data_container = std::list>\n"
                                "class GenericConfigurationHandler {\n"
                                "  data_container<int, std::allocator<int>> m_target_configurations;\n"
                                "};\n"
                                "class TargetConfigurationHandler : public GenericConfigurationHandler<int> { };\n";
            const char exp[] = "class SimulationComponentGroupGenerator { "
                               "std :: list < int , std :: allocator < int > > build ( ) const ; "
                               "} ; "
                               "class GenericConfigurationHandler<int,std::allocator,std::list> ; "
                               "class TargetConfigurationHandler : public GenericConfigurationHandler<int,std::allocator,std::list> { } ; "
                               "class GenericConfigurationHandler<int,std::allocator,std::list> { "
                               "std :: list < int , std :: allocator < int > > m_target_configurations ; "
                               "} ;";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            const char code[] = "std::list<std::allocator<int>> a;\n"
                                "template <class, template <class> class allocator = std::allocator> class b {};\n"
                                "class c : b<int> {};\n";
            const char exp[] = "std :: list < std :: allocator < int > > a ; "
                               "class b<int,std::allocator> ; "
                               "class c : b<int,std::allocator> { } ; "
                               "class b<int,std::allocator> { } ;";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            const char code[] = "template <typename> class a {};\n"
                                "template class a<char>;\n"
                                "template <class, template <class> class a = a> class b {};\n"
                                "class c : b<int> {};\n";
            const char exp[] = "class a<char> ; "
                               "class b<int,a> ; "
                               "class c : b<int,a> { } ; "
                               "class b<int,a> { } ; "
                               "class a<char> { } ;";
            ASSERT_EQUALS(exp, tok(code));
        }
    }

    void template152() { // #9467
        const char code[] = "class Foo {\n"
                            "  template <unsigned int i>\n"
                            "  bool bar() {\n"
                            "    return true;\n"
                            "  }\n"
                            "};\n"
                            "template <>\n"
                            "bool Foo::bar<9>() {\n"
                            "  return true;\n"
                            "}\n"
                            "int global() {\n"
                            "  int bar = 1;\n"
                            "  return bar;\n"
                            "}\n";
        const char exp[] = "class Foo { "
                           "bool bar<9> ( ) ; "
                           "template < unsigned int i > "
                           "bool bar ( ) { "
                           "return true ; "
                           "} "
                           "} ; "
                           "bool Foo :: bar<9> ( ) { "
                           "return true ; "
                           "} "
                           "int global ( ) { "
                           "int bar ; bar = 1 ; "
                           "return bar ; "
                           "}";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template153() { // #9483
        const char code[] = "template <class = b<decltype(a<h>())...>> void i();\n";
        const char exp[] = "template < class = b < decltype ( a < h > ( ) ) ... > > void i ( ) ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template154() { // #9495
        const char code[] = "template <typename S, enable_if_t<(is_compile_string<S>::value), int>> void i(S s);\n";
        const char exp[] = "template < typename S , enable_if_t < ( is_compile_string < S > :: value ) , int > > void i ( S s ) ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template155() { // #9539
        const char code[] = "template <int> int a = 0;\n"
                            "struct b {\n"
                            "  void operator[](int);\n"
                            "};\n"
                            "void c() {\n"
                            "  b d;\n"
                            "  d[a<0>];\n"
                            "}\n";
        const char exp[] = "int a<0> ; "
                           "a<0> = 0 ; "
                           "struct b { "
                           "void operator[] ( int ) ; "
                           "} ; "
                           "void c ( ) { "
                           "b d ; "
                           "d [ a<0> ] ; "
                           "}";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template156() {
        const char code[] = "template <int a> struct c { static constexpr int d = a; };\n"
                            "template <bool b> using e = c<b>;\n"
                            "using f = e<false>;\n"
                            "template <typename> struct g : f {};\n"
                            "template <bool, class, class> using h = e<g<long>::d>;\n"
                            "template <typename> using i = e<g<double>::d>;\n"
                            "template <typename j> using k = e<i<j>::d>;\n"
                            "template <typename j> using l = h<k<j>::d, e<1 < (j)0>, f>;\n"
                            "template <typename> void m(int, int, int) { l<int> d; }\n"
                            "void n() { m<int>(0, 4, 5); }\n";
        (void)tok(code); // don't crash
    }

    void template157() { // #9854
        const char code[] = "template <int a, bool c = a == int()> struct b1 { bool d = c; };\n"
                            "template <int a, bool c = a != int()> struct b2 { bool d = c; };\n"
                            "template <int a, bool c = a < int()> struct b3 { bool d = c; };\n"
                            "template <int a, bool c = a <= int()> struct b4 { bool d = c; };\n"
                            "template <int a, bool c = (a > int())> struct b5 { bool d = c; };\n"
                            "template <int a, bool c = a >= int()> struct b6 { bool d = c; };\n"
                            "b1<0> var1;\n"
                            "b2<0> var2;\n"
                            "b3<0> var3;\n"
                            "b4<0> var4;\n"
                            "b5<0> var5;\n"
                            "b6<0> var6;\n";
        const char exp[] = "struct b1<0,true> ; "
                           "struct b2<0,false> ; "
                           "struct b3<0,false> ; "
                           "struct b4<0,true> ; "
                           "struct b5<0,false> ; "
                           "struct b6<0,true> ; "
                           "b1<0,true> var1 ; "
                           "b2<0,false> var2 ; "
                           "b3<0,false> var3 ; "
                           "b4<0,true> var4 ; "
                           "b5<0,false> var5 ; "
                           "b6<0,true> var6 ; "
                           "struct b6<0,true> { bool d ; d = true ; } ; "
                           "struct b5<0,false> { bool d ; d = false ; } ; "
                           "struct b4<0,true> { bool d ; d = true ; } ; "
                           "struct b3<0,false> { bool d ; d = false ; } ; "
                           "struct b2<0,false> { bool d ; d = false ; } ; "
                           "struct b1<0,true> { bool d ; d = true ; } ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template158() { // daca crash
        const char code[] = "template <typename> class a0{};\n"
                            "template <typename> class a1{};\n"
                            "template <typename> class a2{};\n"
                            "template <typename> class a3{};\n"
                            "template <typename> class a4{};\n"
                            "template <typename> class a5{};\n"
                            "template <typename> class a6{};\n"
                            "template <typename> class a7{};\n"
                            "template <typename> class a8{};\n"
                            "template <typename> class a9{};\n"
                            "template <typename> class a10{};\n"
                            "template <typename> class a11{};\n"
                            "template <typename> class a12{};\n"
                            "template <typename> class a13{};\n"
                            "template <typename> class a14{};\n"
                            "template <typename> class a15{};\n"
                            "template <typename> class a16{};\n"
                            "template <typename> class a17{};\n"
                            "template <typename> class a18{};\n"
                            "template <typename> class a19{};\n"
                            "template <typename> class a20{};\n"
                            "template <typename> class a21{};\n"
                            "template <typename> class a22{};\n"
                            "template <typename> class a23{};\n"
                            "template <typename> class a24{};\n"
                            "template <typename> class a25{};\n"
                            "template <typename> class a26{};\n"
                            "template <typename> class a27{};\n"
                            "template <typename> class a28{};\n"
                            "template <typename> class a29{};\n"
                            "template <typename> class a30{};\n"
                            "template <typename> class a31{};\n"
                            "template <typename> class a32{};\n"
                            "template <typename> class a33{};\n"
                            "template <typename> class a34{};\n"
                            "template <typename> class a35{};\n"
                            "template <typename> class a36{};\n"
                            "template <typename> class a37{};\n"
                            "template <typename> class a38{};\n"
                            "template <typename> class a39{};\n"
                            "template <typename> class a40{};\n"
                            "template <typename> class a41{};\n"
                            "template <typename> class a42{};\n"
                            "template <typename> class a43{};\n"
                            "template <typename> class a44{};\n"
                            "template <typename> class a45{};\n"
                            "template <typename> class a46{};\n"
                            "template <typename> class a47{};\n"
                            "template <typename> class a48{};\n"
                            "template <typename> class a49{};\n"
                            "template <typename> class a50{};\n"
                            "template <typename> class a51{};\n"
                            "template <typename> class a52{};\n"
                            "template <typename> class a53{};\n"
                            "template <typename> class a54{};\n"
                            "template <typename> class a55{};\n"
                            "template <typename> class a56{};\n"
                            "template <typename> class a57{};\n"
                            "template <typename> class a58{};\n"
                            "template <typename> class a59{};\n"
                            "template <typename> class a60{};\n"
                            "template <typename> class a61{};\n"
                            "template <typename> class a62{};\n"
                            "template <typename> class a63{};\n"
                            "template <typename> class a64{};\n"
                            "template <typename> class a65{};\n"
                            "template <typename> class a66{};\n"
                            "template <typename> class a67{};\n"
                            "template <typename> class a68{};\n"
                            "template <typename> class a69{};\n"
                            "template <typename> class a70{};\n"
                            "template <typename> class a71{};\n"
                            "template <typename> class a72{};\n"
                            "template <typename> class a73{};\n"
                            "template <typename> class a74{};\n"
                            "template <typename> class a75{};\n"
                            "template <typename> class a76{};\n"
                            "template <typename> class a77{};\n"
                            "template <typename> class a78{};\n"
                            "template <typename> class a79{};\n"
                            "template <typename> class a80{};\n"
                            "template <typename> class a81{};\n"
                            "template <typename> class a82{};\n"
                            "template <typename> class a83{};\n"
                            "template <typename> class a84{};\n"
                            "template <typename> class a85{};\n"
                            "template <typename> class a86{};\n"
                            "template <typename> class a87{};\n"
                            "template <typename> class a88{};\n"
                            "template <typename> class a89{};\n"
                            "template <typename> class a90{};\n"
                            "template <typename> class a91{};\n"
                            "template <typename> class a92{};\n"
                            "template <typename> class a93{};\n"
                            "template <typename> class a94{};\n"
                            "template <typename> class a95{};\n"
                            "template <typename> class a96{};\n"
                            "template <typename> class a97{};\n"
                            "template <typename> class a98{};\n"
                            "template <typename> class a99{};\n"
                            "template <typename> class a100{};\n"
                            "template <typename> class b {};\n"
                            "b<a0<int>> d0;\n"
                            "b<a1<int>> d1;\n"
                            "b<a2<int>> d2;\n"
                            "b<a3<int>> d3;\n"
                            "b<a4<int>> d4;\n"
                            "b<a5<int>> d5;\n"
                            "b<a6<int>> d6;\n"
                            "b<a7<int>> d7;\n"
                            "b<a8<int>> d8;\n"
                            "b<a9<int>> d9;\n"
                            "b<a10<int>> d10;\n"
                            "b<a11<int>> d11;\n"
                            "b<a12<int>> d12;\n"
                            "b<a13<int>> d13;\n"
                            "b<a14<int>> d14;\n"
                            "b<a15<int>> d15;\n"
                            "b<a16<int>> d16;\n"
                            "b<a17<int>> d17;\n"
                            "b<a18<int>> d18;\n"
                            "b<a19<int>> d19;\n"
                            "b<a20<int>> d20;\n"
                            "b<a21<int>> d21;\n"
                            "b<a22<int>> d22;\n"
                            "b<a23<int>> d23;\n"
                            "b<a24<int>> d24;\n"
                            "b<a25<int>> d25;\n"
                            "b<a26<int>> d26;\n"
                            "b<a27<int>> d27;\n"
                            "b<a28<int>> d28;\n"
                            "b<a29<int>> d29;\n"
                            "b<a30<int>> d30;\n"
                            "b<a31<int>> d31;\n"
                            "b<a32<int>> d32;\n"
                            "b<a33<int>> d33;\n"
                            "b<a34<int>> d34;\n"
                            "b<a35<int>> d35;\n"
                            "b<a36<int>> d36;\n"
                            "b<a37<int>> d37;\n"
                            "b<a38<int>> d38;\n"
                            "b<a39<int>> d39;\n"
                            "b<a40<int>> d40;\n"
                            "b<a41<int>> d41;\n"
                            "b<a42<int>> d42;\n"
                            "b<a43<int>> d43;\n"
                            "b<a44<int>> d44;\n"
                            "b<a45<int>> d45;\n"
                            "b<a46<int>> d46;\n"
                            "b<a47<int>> d47;\n"
                            "b<a48<int>> d48;\n"
                            "b<a49<int>> d49;\n"
                            "b<a50<int>> d50;\n"
                            "b<a51<int>> d51;\n"
                            "b<a52<int>> d52;\n"
                            "b<a53<int>> d53;\n"
                            "b<a54<int>> d54;\n"
                            "b<a55<int>> d55;\n"
                            "b<a56<int>> d56;\n"
                            "b<a57<int>> d57;\n"
                            "b<a58<int>> d58;\n"
                            "b<a59<int>> d59;\n"
                            "b<a60<int>> d60;\n"
                            "b<a61<int>> d61;\n"
                            "b<a62<int>> d62;\n"
                            "b<a63<int>> d63;\n"
                            "b<a64<int>> d64;\n"
                            "b<a65<int>> d65;\n"
                            "b<a66<int>> d66;\n"
                            "b<a67<int>> d67;\n"
                            "b<a68<int>> d68;\n"
                            "b<a69<int>> d69;\n"
                            "b<a70<int>> d70;\n"
                            "b<a71<int>> d71;\n"
                            "b<a72<int>> d72;\n"
                            "b<a73<int>> d73;\n"
                            "b<a74<int>> d74;\n"
                            "b<a75<int>> d75;\n"
                            "b<a76<int>> d76;\n"
                            "b<a77<int>> d77;\n"
                            "b<a78<int>> d78;\n"
                            "b<a79<int>> d79;\n"
                            "b<a80<int>> d80;\n"
                            "b<a81<int>> d81;\n"
                            "b<a82<int>> d82;\n"
                            "b<a83<int>> d83;\n"
                            "b<a84<int>> d84;\n"
                            "b<a85<int>> d85;\n"
                            "b<a86<int>> d86;\n"
                            "b<a87<int>> d87;\n"
                            "b<a88<int>> d88;\n"
                            "b<a89<int>> d89;\n"
                            "b<a90<int>> d90;\n"
                            "b<a91<int>> d91;\n"
                            "b<a92<int>> d92;\n"
                            "b<a93<int>> d93;\n"
                            "b<a94<int>> d94;\n"
                            "b<a95<int>> d95;\n"
                            "b<a96<int>> d96;\n"
                            "b<a97<int>> d97;\n"
                            "b<a98<int>> d98;\n"
                            "b<a99<int>> d99;\n"
                            "b<a100<int>> d100;\n";
        // don't bother checking the output because this is not instantiated properly
        (void)tok(code); // don't crash

        const char code2[] = "template<typename T> void f();\n" // #11489
                             "template<typename T> void f(int);\n"
                             "void g() {\n"
                             "    f<int>();\n"
                             "    f<char>(1);\n"
                             "}\n"
                             "template<typename T>\n"
                             "void f(int) {}\n"
                             "template<typename T>\n"
                             "void f() {\n"
                             "    f<T>(0);\n"
                             "}\n";
        const char exp2[] = "template < typename T > void f ( ) ; "
                            "void f<char> ( int ) ; "
                            "void f<int> ( int ) ; "
                            "void g ( ) { f<int> ( ) ; f<char> ( 1 ) ; } "
                            "void f<char> ( int ) { } "
                            "void f<int> ( ) { f<int> ( 0 ) ; }";
        ASSERT_EQUALS(exp2, tok(code2));
    }

    void template159() {  // #9886
        const char code[] = "struct impl { template <class T> static T create(); };\n"
                            "template<class T, class U, class = decltype(impl::create<T>()->impl::create<U>())>\n"
                            "struct tester{};\n"
                            "tester<impl*, int> ti;\n"
                            "template<class T, class U, class = decltype(impl::create<T>()->impl::create<U>())>\n"
                            "int test() { return 0; }\n"
                            "int i = test<impl*, int>();\n";
        const char exp[]  = "struct impl { template < class T > static T create ( ) ; } ; "
                            "struct tester<impl*,int,decltype(impl::create<impl*>().impl::create<int>())> ; "
                            "tester<impl*,int,decltype(impl::create<impl*>().impl::create<int>())> ti ; "
                            "int test<impl*,int,decltype(impl::create<impl*>().impl::create<int>())> ( ) ; "
                            "int i ; i = test<impl*,int,decltype(impl::create<impl*>().impl::create<int>())> ( ) ; "
                            "int test<impl*,int,decltype(impl::create<impl*>().impl::create<int>())> ( ) { return 0 ; } "
                            "struct tester<impl*,int,decltype(impl::create<impl*>().impl::create<int>())> { } ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template160() {
        const char code[] = "struct Fred {\n"
                            "    template <typename T> static void foo() { }\n"
                            "    template <typename T> static void foo(T) { }\n"
                            "};\n"
                            "template void Fred::foo<char>();\n"
                            "template <> void Fred::foo<bool>() { }\n"
                            "template void Fred::foo<float>(float);\n"
                            "template <> void Fred::foo<int>(int) { }\n";
        const char exp[]  = "struct Fred { "
                            "static void foo<bool> ( ) ; "
                            "static void foo<char> ( ) ; "
                            "static void foo<int> ( int ) ; "
                            "static void foo<float> ( float ) ; "
                            "} ; "
                            "void Fred :: foo<bool> ( ) { } "
                            "void Fred :: foo<int> ( int ) { } "
                            "void Fred :: foo<float> ( float ) { } "
                            "void Fred :: foo<char> ( ) { }";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template161() {
        const char code[] = "struct JobEntry { };\n"
                            "template<class T>\n"
                            "struct adapter : public T {\n"
                            "    template<class... Args>\n"
                            "    adapter(Args&&... args) : T{ std::forward<Args>(args)... } {}\n"
                            "};\n"
                            "void foo() {\n"
                            "   auto notifyJob = std::make_shared<adapter<JobEntry>> ();\n"
                            "}\n";
        const char exp[]  = "???";
        const char act[]  = "struct JobEntry { } ; "
                            "struct adapter<JobEntry> ; "
                            "void foo ( ) { "
                            "auto notifyJob ; notifyJob = std :: make_shared < adapter<JobEntry> > ( ) ; "
                            "} "
                            "struct adapter<JobEntry> : public JobEntry { "
                            "template < class ... Args > "
                            "adapter<JobEntry> ( Args && ... args ) : JobEntry { std :: forward < Args > ( args ) ... } { } "
                            "} ;";
        TODO_ASSERT_EQUALS(exp, act, tok(code));
    }

    void template162() {
        const char code[] = "template <std::size_t N>\n"
                            "struct CountryCode {\n"
                            "    CountryCode(std::string cc);\n"
                            "};\n"
                            "template <std::size_t N>\n"
                            "CountryCode<N>::CountryCode(std::string cc) : m_String{std::move(cc)} {\n"
                            "}\n"
                            "template class CountryCode<2>;\n"
                            "template class CountryCode<3>;\n";
        const char exp[]  = "struct CountryCode<2> ; "
                            "struct CountryCode<3> ; "
                            "struct CountryCode<2> { "
                            "CountryCode<2> ( std :: string cc ) ; "
                            "} ; "
                            "CountryCode<2> :: CountryCode<2> ( std :: string cc ) : m_String { std :: move ( cc ) } { "
                            "} "
                            "struct CountryCode<3> { "
                            "CountryCode<3> ( std :: string cc ) ; "
                            "} ; "
                            "CountryCode<3> :: CountryCode<3> ( std :: string cc ) : m_String { std :: move ( cc ) } { "
                            "}";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template163() { // #9685 syntax error
        const char code[] = "extern \"C++\" template < typename T > T * test ( ) { return nullptr ; }\n";
        const char expected[] = "template < typename T > T * test ( ) { return nullptr ; }";
        ASSERT_EQUALS(expected, tok(code));
    }

    void template164() {  // #9394
        const char code[] = "template <class TYPE>\n"
                            "struct A {\n"
                            "    A();\n"
                            "    ~A();\n"
                            "    static void f();\n"
                            "};\n"
                            "template <class TYPE>\n"
                            "A<TYPE>::A() { }\n"
                            "template <class TYPE>\n"
                            "A<TYPE>::~A() { }\n"
                            "template <class TYPE>\n"
                            "void A<TYPE>::f() { }\n"
                            "template class A<int>;\n"
                            "template class A<float>;\n";
        const char exp[]  = "struct A<int> ; "
                            "struct A<float> ; "
                            "struct A<int> { "
                            "A<int> ( ) ; "
                            "~ A<int> ( ) ; "
                            "static void f ( ) ; "
                            "} ; "
                            "A<int> :: A<int> ( ) { } "
                            "A<int> :: ~ A<int> ( ) { } "
                            "void A<int> :: f ( ) { } "
                            "struct A<float> { "
                            "A<float> ( ) ; "
                            "~ A<float> ( ) ; "
                            "static void f ( ) ; "
                            "} ; "
                            "A<float> :: A<float> ( ) { } "
                            "A<float> :: ~ A<float> ( ) { } "
                            "void A<float> :: f ( ) { }";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template165() { // #10032 syntax error
        const char code[] = "struct MyStruct {\n"
                            "    template<class T>\n"
                            "    bool operator()(const T& l, const T& r) const {\n"
                            "        return l.first < r.first;\n"
                            "    }\n"
                            "};\n";
        const char exp[]  = "struct MyStruct { "
                            "template < class T > "
                            "bool operator() ( const T & l , const T & r ) const { "
                            "return l . first < r . first ; "
                            "} "
                            "} ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template166() { // #10081 hang
        const char code[] = "template <typename T, size_t k = (T::s < 3) ? 0 : 3>\n"
                            "void foo() {}\n"
                            "foo<T>();\n";
        const char exp[]  = "void foo<T,(T::s<3)?0:3> ( ) ; "
                            "foo<T,(T::s<3)?0:3> ( ) ; "
                            "void foo<T,(T::s<3)?0:3> ( ) { }";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template167() {
        const char code[] = "struct MathLib {\n"
                            "    template<class T> static std::string toString(T value) {\n"
                            "        return std::string{};\n"
                            "    }\n"
                            "};\n"
                            "template<> std::string MathLib::toString(double value);\n"
                            "template<> std::string MathLib::toString(double value) {\n"
                            "    return std::string{std::to_string(value)};\n"
                            "}\n"
                            "void foo() {\n"
                            "    std::string str = MathLib::toString(1.0);\n"
                            "}\n";
        const char exp[]  = "struct MathLib { "
                            "static std :: string toString<double> ( double value ) ; "
                            "template < class T > static std :: string toString ( T value ) { "
                            "return std :: string { } ; "
                            "} "
                            "} ; "
                            "std :: string MathLib :: toString<double> ( double value ) { "
                            "return std :: string { std :: to_string ( value ) } ; "
                            "} "
                            "void foo ( ) { "
                            "std :: string str ; str = MathLib :: toString<double> ( 1.0 ) ; "
                            "}";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template168() {
        const char code[] = "template < typename T, typename U > struct type { };\n"
                            "template < > struct type < bool, bool > {};\n"
                            "template < > struct type < unsigned char, unsigned char > {};\n"
                            "template < > struct type < char, char > {};\n"
                            "template < > struct type < signed char, signed char > {};\n"
                            "template < > struct type < unsigned short, unsigned short > {};\n"
                            "template < > struct type < short, short > {};\n"
                            "template < > struct type < unsigned int, unsigned int > {};\n"
                            "template < > struct type < int, int > {};\n"
                            "template < > struct type < unsigned long long, unsigned long long > {};\n"
                            "template < > struct type < long long, long long > {};\n"
                            "template < > struct type < double, double > {};\n"
                            "template < > struct type < float, float > {};\n"
                            "template < > struct type < long double, long double > {};\n";
        const char exp[]  = "struct type<longdouble,longdouble> ; "
                            "struct type<float,float> ; "
                            "struct type<double,double> ; "
                            "struct type<longlong,longlong> ; "
                            "struct type<unsignedlonglong,unsignedlonglong> ; "
                            "struct type<int,int> ; "
                            "struct type<unsignedint,unsignedint> ; "
                            "struct type<short,short> ; "
                            "struct type<unsignedshort,unsignedshort> ; "
                            "struct type<signedchar,signedchar> ; "
                            "struct type<char,char> ; "
                            "struct type<unsignedchar,unsignedchar> ; "
                            "struct type<bool,bool> ; "
                            "template < typename T , typename U > struct type { } ; "
                            "struct type<bool,bool> { } ; "
                            "struct type<unsignedchar,unsignedchar> { } ; "
                            "struct type<char,char> { } ; "
                            "struct type<signedchar,signedchar> { } ; "
                            "struct type<unsignedshort,unsignedshort> { } ; "
                            "struct type<short,short> { } ; "
                            "struct type<unsignedint,unsignedint> { } ; "
                            "struct type<int,int> { } ; "
                            "struct type<unsignedlonglong,unsignedlonglong> { } ; "
                            "struct type<longlong,longlong> { } ; "
                            "struct type<double,double> { } ; "
                            "struct type<float,float> { } ; "
                            "struct type<longdouble,longdouble> { } ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template169() {
        const char code[] = "template < typename T> struct last { T t; };\n"
                            "template < typename T > struct CImgList { T t; };\n"
                            "CImgList < last < bool > > c1;\n"
                            "CImgList < last < signed char > > c2;\n"
                            "CImgList < last < unsigned char > > c3;\n"
                            "CImgList < last < char > > c4;\n"
                            "CImgList < last < unsigned short > > c5;\n"
                            "CImgList < last < short > > c6;\n"
                            "CImgList < last < unsigned int > > c7;\n"
                            "CImgList < last < int > > c8;\n"
                            "CImgList < last < unsigned long > > c9;\n"
                            "CImgList < last < long > > c10;\n"
                            "CImgList < last < unsigned long long > > c11;\n"
                            "CImgList < last < long long > > c12;\n"
                            "CImgList < last < float > > c13;\n"
                            "CImgList < last < double > > c14;\n"
                            "CImgList < last < long double > > c15;\n";
        const char exp[]  = "struct last<bool> ; "
                            "struct last<signedchar> ; "
                            "struct last<unsignedchar> ; "
                            "struct last<char> ; "
                            "struct last<unsignedshort> ; "
                            "struct last<short> ; "
                            "struct last<unsignedint> ; "
                            "struct last<int> ; "
                            "struct last<unsignedlong> ; "
                            "struct last<long> ; "
                            "struct last<unsignedlonglong> ; "
                            "struct last<longlong> ; "
                            "struct last<float> ; "
                            "struct last<double> ; "
                            "struct last<longdouble> ; "
                            "struct CImgList<last<bool>> ; "
                            "struct CImgList<last<signedchar>> ; "
                            "struct CImgList<last<unsignedchar>> ; "
                            "struct CImgList<last<char>> ; "
                            "struct CImgList<last<unsignedshort>> ; "
                            "struct CImgList<last<short>> ; "
                            "struct CImgList<last<unsignedint>> ; "
                            "struct CImgList<last<int>> ; "
                            "struct CImgList<last<unsignedlong>> ; "
                            "struct CImgList<last<long>> ; "
                            "struct CImgList<last<unsignedlonglong>> ; "
                            "struct CImgList<last<longlong>> ; "
                            "struct CImgList<last<float>> ; "
                            "struct CImgList<last<double>> ; "
                            "struct CImgList<last<longdouble>> ; "
                            "CImgList<last<bool>> c1 ; "
                            "CImgList<last<signedchar>> c2 ; "
                            "CImgList<last<unsignedchar>> c3 ; "
                            "CImgList<last<char>> c4 ; "
                            "CImgList<last<unsignedshort>> c5 ; "
                            "CImgList<last<short>> c6 ; "
                            "CImgList<last<unsignedint>> c7 ; "
                            "CImgList<last<int>> c8 ; "
                            "CImgList<last<unsignedlong>> c9 ; "
                            "CImgList<last<long>> c10 ; "
                            "CImgList<last<unsignedlonglong>> c11 ; "
                            "CImgList<last<longlong>> c12 ; "
                            "CImgList<last<float>> c13 ; "
                            "CImgList<last<double>> c14 ; "
                            "CImgList<last<longdouble>> c15 ; "
                            "struct CImgList<last<bool>> { last<bool> t ; } ; "
                            "struct CImgList<last<signedchar>> { last<signedchar> t ; } ; "
                            "struct CImgList<last<unsignedchar>> { last<unsignedchar> t ; } ; "
                            "struct CImgList<last<char>> { last<char> t ; } ; "
                            "struct CImgList<last<unsignedshort>> { last<unsignedshort> t ; } ; "
                            "struct CImgList<last<short>> { last<short> t ; } ; "
                            "struct CImgList<last<unsignedint>> { last<unsignedint> t ; } ; "
                            "struct CImgList<last<int>> { last<int> t ; } ; "
                            "struct CImgList<last<unsignedlong>> { last<unsignedlong> t ; } ; "
                            "struct CImgList<last<long>> { last<long> t ; } ; "
                            "struct CImgList<last<unsignedlonglong>> { last<unsignedlonglong> t ; } ; "
                            "struct CImgList<last<longlong>> { last<longlong> t ; } ; "
                            "struct CImgList<last<float>> { last<float> t ; } ; "
                            "struct CImgList<last<double>> { last<double> t ; } ; "
                            "struct CImgList<last<longdouble>> { last<longdouble> t ; } ; "
                            "struct last<bool> { bool t ; } ; "
                            "struct last<signedchar> { signed char t ; } ; "
                            "struct last<unsignedchar> { unsigned char t ; } ; "
                            "struct last<char> { char t ; } ; "
                            "struct last<unsignedshort> { unsigned short t ; } ; "
                            "struct last<short> { short t ; } ; "
                            "struct last<unsignedint> { unsigned int t ; } ; "
                            "struct last<int> { int t ; } ; "
                            "struct last<unsignedlong> { unsigned long t ; } ; "
                            "struct last<long> { long t ; } ; "
                            "struct last<unsignedlonglong> { unsigned long long t ; } ; "
                            "struct last<longlong> { long long t ; } ; "
                            "struct last<float> { float t ; } ; "
                            "struct last<double> { double t ; } ; "
                            "struct last<longdouble> { long double t ; } ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template170() { // crash
        const char code[] = "template <int b> int a = 0;\n"
                            "void c() {\n"
                            "  a<1>;\n"
                            "  [](auto b) {};\n"
                            "}\n";
        const char exp[]  = "int a<1> ; a<1> = 0 ; "
                            "void c ( ) { "
                            "a<1> ; "
                            "[ ] ( auto b ) { } ; "
                            "}";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template171() { // crash
        const char code[] = "template <int> struct c { enum { b }; };\n"
                            "template <int> struct h { enum { d }; enum { e }; };\n"
                            "template <int f, long = h<f>::d, int g = h<f>::e> class i { enum { e = c<g>::b }; };\n"
                            "void j() { i<2> a; }\n";
        const char exp[]  = "struct c<h<2>::e> ; "
                            "struct h<2> ; "
                            "class i<2,h<2>::d,h<2>::e> ; "
                            "void j ( ) { i<2,h<2>::d,h<2>::e> a ; } "
                            "class i<2,h<2>::d,h<2>::e> { enum Anonymous3 { e = c<h<2>::e> :: b } ; } ; "
                            "struct h<2> { enum Anonymous1 { d } ; enum Anonymous2 { e } ; } ; "
                            "struct c<h<2>::e> { enum Anonymous0 { b } ; } ;";
        const char act[]  = "struct c<h<2>::e> ; "
                            "template < int > struct h { enum Anonymous1 { d } ; enum Anonymous2 { e } ; } ; "
                            "class i<2,h<2>::d,h<2>::e> ; "
                            "void j ( ) { i<2,h<2>::d,h<2>::e> a ; } "
                            "class i<2,h<2>::d,h<2>::e> { enum Anonymous3 { e = c<h<2>::e> :: b } ; } ; "
                            "struct c<h<2>::e> { enum Anonymous0 { b } ; } ;";
        TODO_ASSERT_EQUALS(exp, act, tok(code));
    }

    void template172() { // #10258 crash
        const char code[] = "template<typename T, typename... Args>\n"
                            "void bar(T t, Args&&... args) { }\n"
                            "void foo() { bar<int>(0, 1); }\n";
        const char exp[]  = "void bar<int> ( int t , Args && ... args ) ; "
                            "void foo ( ) { bar<int> ( 0 , 1 ) ; } "
                            "void bar<int> ( int t , Args && ... args ) { }";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template173() { // #10332 crash
        const char code[] = "namespace a {\n"
                            "template <typename, typename> struct b;\n"
                            "template <template <typename, typename> class = b> class c;\n"
                            "using d = c<>;\n"
                            "template <template <typename, typename = void> class> class c {};\n"
                            "}\n"
                            "namespace std {\n"
                            "template <> void swap<a::d>(a::d &, a::d &) {}\n"
                            "}\n";
        const char exp[]  = "namespace a { "
                            "template < typename , typename > struct b ; "
                            "template < template < typename , typename > class > class c ; "
                            "class c<b> ; "
                            "} "
                            "namespace std { "
                            "void swap<a::c<b>> ( a :: c<b> & , a :: c<b> & ) ; "
                            "void swap<a::c<b>> ( a :: c<b> & , a :: c<b> & ) { } "
                            "} "
                            "class a :: c<b> { } ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template174()
    { // #10506 hang
        const char code[] = "namespace a {\n"
                            "template <typename> using b = int;\n"
                            "template <typename c> c d() { return d<b<c>>(); }\n"
                            "}\n"
                            "void e() { a::d<int>(); }\n";
        const char exp[] = "namespace a { int d<int> ( ) ; } "
                           "void e ( ) { a :: d<int> ( ) ; } "
                           "int a :: d<int> ( ) { return d < int > ( ) ; }";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template175() // #10908
    {
        const char code[] = "template <typename T, int value> T Get() {return value;}\n"
                            "char f() { Get<int,10>(); }\n";
        const char exp[] = "int Get<int,10> ( ) ; "
                           "char f ( ) { Get<int,10> ( ) ; } "
                           "int Get<int,10> ( ) { return 10 ; }";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template176() // #11146 don't crash
    {
        const char code[] = "struct a {\n"
                            "    template <typename> class b {};\n"
                            "};\n"
                            "struct c {\n"
                            "    template <typename> a::b<int> d();\n"
                            "    ;\n"
                            "};\n"
                            "template <typename> a::b<int> c::d() {}\n"
                            "template <> class a::b<int> c::d<int>() { return {}; };\n";
        const char exp[] = "struct a { "
                           "class b<int> c :: d<int> ( ) ; "
                           "template < typename > class b { } ; "
                           "} ; "
                           "struct c { a :: b<int> d<int> ( ) ; } ; "
                           "class a :: b<int> c :: d<int> ( ) { return { } ; } ; "
                           "a :: b<int> c :: d<int> ( ) { }";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template177() {
        const char code[] = "template <typename Encoding, typename Allocator>\n"
                            "class C { xyz<Encoding, Allocator> x; };\n"
                            "C<UTF8<>, MemoryPoolAllocator<>> c;\n";
        const char exp[] = "class C<UTF8<>,MemoryPoolAllocator<>> ; "
                           "C<UTF8<>,MemoryPoolAllocator<>> c ; "
                           "class C<UTF8<>,MemoryPoolAllocator<>> { xyz < UTF8 < > , MemoryPoolAllocator < > > x ; } ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template178() {
        const char code[] = "template<typename T>\n" // #11893
                            "void g() {\n"
                            "    for (T i = 0; i < T{ 3 }; ++i) {}\n"
                            "}\n"
                            "void f() {\n"
                            "    g<int>();\n"
                            "}\n";
        const char exp[] = "void g<int> ( ) ; void f ( ) { g<int> ( ) ; } void g<int> ( ) { for ( int i = 0 ; i < int { 3 } ; ++ i ) { } }";
        ASSERT_EQUALS(exp, tok(code));

        const char code2[] = "template<typename T>\n"
                             "struct S {\n"
                             "    T c;\n"
                             "    template<typename U>\n"
                             "    void g() {\n"
                             "        for (U i = 0; i < U{ 3 }; ++i) {}\n"
                             "    }\n"
                             "};\n"
                             "void f() {\n"
                             "    S<char> s{};\n"
                             "    s.g<int>();\n"
                             "}\n";
        const char exp2[] = "struct S<char> ; void f ( ) { S<char> s { } ; s . g<int> ( ) ; } struct S<char> { char c ; void g<int> ( ) ; } ; "
                            "void S<char> :: g<int> ( ) { for ( int i = 0 ; i < int { 3 } ; ++ i ) { } }";
        ASSERT_EQUALS(exp2, tok(code2));
    }

    void template179() {
        const char code[] = "template <typename T, typename C>\n" // #13498
                            "struct B {\n"
                            "    int a;\n"
                            "    int b;\n"
                            "};\n"
                            "template <typename T>\n"
                            "struct B<T, void> {\n"
                            "    int a;\n"
                            "};\n"
                            "void f() {\n"
                            "    B<int, int>{ 0, {} };\n"
                            "}\n";
        const char exp[] = "struct B<int,int> ; "
                           "template < typename T > struct B < T , void > { int a ; } ; "
                           "void f ( ) { B<int,int> { 0 , { } } ; } "
                           "struct B<int,int> { int a ; int b ; } ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template180() {
        const char code[] = "template<int C>\n" // #13680
                            "int f() {\n"
                            "    return dostuff(C);\n"
                            "}\n"
                            "void g() {\n"
                            "    f<static_cast<int>(0U)>();\n"
                            "}\n";
        const char exp[] = "int f<static_cast<int>(0U)> ( ) ; "
                           "void g ( ) { "
                           "f<static_cast<int>(0U)> ( ) ; "
                           "} "
                           "int f<static_cast<int>(0U)> ( ) { "
                           "return dostuff ( static_cast < int > ( 0U ) ) ; "
                           "}";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template181() {
        const char code[] = "struct K { bool b; };\n" // #13747
                            "template<bool b>\n"
                            "void f(struct K* k) {\n"
                            "    assert(b == k->b);\n"
                            "}\n"
                            "void g(struct K* k) {\n"
                            "    f<false>(k);\n"
                            "}\n";
        const char exp[] = "struct K { bool b ; } ; "
                           "void f<false> ( struct K * k ) ; "
                           "void g ( struct K * k ) { "
                           "f<false> ( k ) ; "
                           "} "
                           "void f<false> ( struct K * k ) { "
                           "assert ( false == k . b ) ; "
                           "}";
        ASSERT_EQUALS(exp, tok(code));

        const char code2[] = "namespace N { bool b = false; }\n" // #13759
                             "template<bool b>\n"
                             "void f() {\n"
                             "    assert(b == N::b);\n"
                             "}\n"
                             "void g() {\n"
                             "    f<false>();\n"
                             "}\n";
        const char exp2[] = "namespace N { bool b ; b = false ; } "
                            "void f<false> ( ) ; "
                            "void g ( ) { "
                            "f<false> ( ) ; "
                            "} "
                            "void f<false> ( ) { "
                            "assert ( false == N :: b ) ; "
                            "}";
        ASSERT_EQUALS(exp2, tok(code2));
    }

    void template182() {
        const char code[] = "template <class...>\n"
                            "auto f() {\n"
                            "    return [](auto&&...) {};\n"
                            "}\n";
        const char exp[] = "template < class ... > auto f ( ) { return [ ] ( auto && ... ) { } ; }";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template183() { // #11498
        const char code[] = "template <typename T>\n"
                            "struct S {\n"
                            "    void f();\n"
                            "    using X = decltype(&S<T>::f);\n"
                            "private:\n"
                            "    X x;\n"
                            "};\n"
                            "S<int> s;\n";
        const char exp[] = "struct S<int> ; "
                           "S<int> s ; "
                           "struct S<int> { "
                           "void f ( ) ; "
                           "private: "
                           "decltype ( & S<int> :: f ) x ; "
                           "} ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template184() {
        const char code[] = "template <typename T>\n"
                            "T g(T x) {\n"
                            "  return x;\n"
                            "}\n"
                            "template <>\n"
                            "float g<float>(float x) {\n"
                            "  return x + 1.0f;\n"
                            "}\n"
                            "void f(int i) {\n"
                            "  g(i);\n"
                            "  g(1.0f);\n"
                            "}\n";
        const char exp[] = "float g<float> ( float x ) ; "
                           "int g<int> ( int x ) ; "
                           "float g<float> ( float x ) {"
                           " return x + 1.0f ; "
                           "} "
                           "void f ( int i ) {"
                           " g<int> ( i ) ;"
                           " g<float> ( 1.0f ) ; "
                           "} "
                           "int g<int> ( int x ) { return x ; }";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template185() {
        const char code[] = "struct S { int a; int b; };\n"
                            "template <S s> struct V { int i = s.b; using T = int; T t; };\n"
                            "V<S{1, 2}> v;\n";
        const char exp[] = "struct S { int a ; int b ; } ; "
                           "struct V<S{1,2}> ; "
                           "V<S{1,2}> v ; "
                           "struct V<S{1,2}> { int i ; i = S { 1 , 2 } . b ; int t ; } ;";
        ASSERT_EQUALS(exp, tok(code));
        ASSERT_EQUALS("", errout_str());
    }

    void template186() {
        const char code[] = "template <class T> void g() {}\n"
                            "int f(int d, int v) { return d < 1 ? 3 : v / 2 < 1 && d > (v); }\n";
        const char exp[] = "template < class T > void g ( ) { } "
                           "int f ( int d , int v ) { return d < 1 ? 3 : v / 2 < 1 && d > ( v ) ; }";
        ASSERT_EQUALS(exp, tok(code));
        ASSERT_EQUALS("", errout_str());
    }

    void template187() {
        {
            const char code[] = "struct S { int a; int b; };\n"
                                "template <S s> int get(int k = s.b) { return k; }\n"
                                "int y = get<S{1>0, 2}>();\n";
            const char exp[] = "struct S { int a ; int b ; } ; "
                               "int get<S{1>0,2}> ( int k = S { 1 > 0 , 2 } . b ) ; "
                               "int y ; y = get<S{1>0,2}> ( ) ; "
                               "int get<S{1>0,2}> ( int k = S { 1 > 0 , 2 } . b ) { return k ; }";
            ASSERT_EQUALS(exp, tok(code));
            ASSERT_EQUALS("", errout_str());
        }
        {
            const char code[] = "struct S { int a; int b; };\n"
                                "template <S s> struct V { int x[s.b]; };\n"
                                "V<S{1>0, 2}> v;\n"
                                "V<S{1>0, 9}> w;\n";
            const char exp[] = "struct S { int a ; int b ; } ; "
                               "struct V<S{1>0,2}> ; "
                               "struct V<S{1>0,9}> ; "
                               "V<S{1>0,2}> v ; "
                               "V<S{1>0,9}> w ; "
                               "struct V<S{1>0,2}> { int x [ S { 1 > 0 , 2 } . b ] ; } ; "
                               "struct V<S{1>0,9}> { int x [ S { 1 > 0 , 9 } . b ] ; } ;";
            ASSERT_EQUALS(exp, tok(code));
            ASSERT_EQUALS("", errout_str());
        }
        {
            const char code[] = "struct S { int a; int b; };\n"
                                "template <S s, class T> struct V { T t; int x[s.b]; };\n"
                                "V<S{1, 2}, char> v;\n";
            const char exp[] = "struct S { int a ; int b ; } ; "
                               "struct V<S{1,2},char> ; "
                               "V<S{1,2},char> v ; "
                               "struct V<S{1,2},char> { char t ; int x [ S { 1 , 2 } . b ] ; } ;";
            ASSERT_EQUALS(exp, tok(code));
            ASSERT_EQUALS("", errout_str());
        }
    }

    void template188() {
        const char code[] = "template <int N> struct A { int x[N]; };\n"
                            "A<int{1 > 0 ? 5 : 0}> a;\n"
                            "A<int{1 ? 5 : 0}> b;\n"
                            "A<(1 > 0 ? 5 : 0)> c;\n";
        const char exp[] = "struct A<int{1>0?5:0}> ; "
                           "struct A<int{5}> ; "
                           "struct A<5> ; "
                           "A<int{1>0?5:0}> a ; "
                           "A<int{5}> b ; "
                           "A<5> c ; "
                           "struct A<int{1>0?5:0}> { int x [ int { 1 > 0 ? 5 : 0 } ] ; } ; "
                           "struct A<int{5}> { int x [ int { 5 } ] ; } ; "
                           "struct A<5> { int x [ 5 ] ; } ;";
        ASSERT_EQUALS(exp, tok(code));
        ASSERT_EQUALS("", errout_str());

        // the array size has two possible values
        const char code2[] = "template <int N> struct A { int x[N]; };\n"
                             "A<(X > 0 ? 5 : 3)> a;\n"
                             "A<X ? 5 : 3> b;\n";
        const char exp2[] = "struct A<(X>0?5:3)> ; "
                            "struct A<X?5:3> ; "
                            "A<(X>0?5:3)> a ; "
                            "A<X?5:3> b ; "
                            "struct A<(X>0?5:3)> { int x [ ( X > 0 ? 5 : 3 ) ] ; } ; "
                            "struct A<X?5:3> { int x [ X ? 5 : 3 ] ; } ;";
        ASSERT_EQUALS(exp2, tok(code2));
    }

    void template_specialization_1() {  // #7868 - template specialization template <typename T> struct S<C<T>> {..};
        const char code[] = "template <typename T> struct C {};\n"
                            "template <typename T> struct S {a};\n"
                            "template <typename T> struct S<C<T>> {b};\n"
                            "S<int> s;\n";
        const char exp[]  = "template < typename T > struct C { } ; struct S<int> ; template < typename T > struct S < C < T > > { b } ; S<int> s ; struct S<int> { a } ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template_specialization_2() {  // #7868 - template specialization template <typename T> struct S<C<T>> {..};
        const char code[] = "template <typename T> struct C {};\n"
                            "template <typename T> struct S {a};\n"
                            "template <typename T> struct S<C<T>> {b};\n"
                            "S<C<int>> s;\n";
        const char exp[]  = "template < typename T > struct C { } ; template < typename T > struct S { a } ; struct S<C<int>> ; S<C<int>> s ; struct S<C<int>> { b } ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template_specialization_3() {
        const char code[] = "namespace N {\n" // #12312
                            "    template <typename T>\n"
                            "    bool equal(const T&);\n"
                            "    template <>\n"
                            "    bool equal<int>(const int&) { return false; }\n"
                            "}\n"
                            "void f(bool equal, int i) { if (equal) {} }\n";
        const char exp[] = "namespace N { "
                           "bool equal<int> ( const int & ) ; "
                           "template < typename T > "
                           "bool equal ( const T & ) ; "
                           "bool equal<int> ( const int & ) { return false ; } "
                           "} "
                           "void f ( bool equal , int i ) { if ( equal ) { } }";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template_enum() {
        const char code[] = "template <class T>\n"
                            "struct Unconst {\n"
                            "    typedef T type;\n"
                            "};\n"
                            "template <class T>\n"
                            "struct Unconst<const T> {\n"
                            "    typedef T type;\n"
                            "};\n"
                            "template <class T>\n"
                            "struct Unconst<const T&> {\n"
                            "    typedef T& type;\n"
                            "};\n"
                            "template <class T>\n"
                            "struct Unconst<T* const> {\n"
                            "    typedef T* type;\n"
                            "};\n"
                            "template <class T1, class T2>\n"
                            "struct type_equal {\n"
                            "    enum {  value = 0   };\n"
                            "};\n"
                            "template <class T>\n"
                            "struct type_equal<T, T> {\n"
                            "    enum {  value = 1   };\n"
                            "};\n"
                            "template<class T>\n"
                            "struct template_is_const\n"
                            "{\n"
                            "    enum {value = !type_equal<T, typename Unconst<T>::type>::value  };\n"
                            "};\n";
        const char exp[] = "template < class T > struct Unconst { } ; "
                           "template < class T > struct Unconst < const T > { } ; "
                           "template < class T > struct Unconst < const T & > { } ; "
                           "template < class T > struct Unconst < T * const > { } ; "
                           "template < class T1 , class T2 > struct type_equal { enum Anonymous0 { value = 0 } ; } ; "
                           "template < class T > struct type_equal < T , T > { enum Anonymous1 { value = 1 } ; } ; "
                           "template < class T > struct template_is_const { enum Anonymous2 { value = ! type_equal < T , Unconst < T > :: type > :: value } ; } ;";
        ASSERT_EQUALS(exp, tok(code));
    }

    void template_default_parameter() {
        {
            const char code[] = "template <class T, int n=3>\n"
                                "class A\n"
                                "{ T ar[n]; };\n"
                                "\n"
                                "void f()\n"
                                "{\n"
                                "    A<int,2> a1;\n"
                                "    A<int> a2;\n"
                                "}\n";
            const char expected[] = "class A<int,2> ; "
                                    "class A<int,3> ; "
                                    "void f ( ) "
                                    "{"
                                    " A<int,2> a1 ;"
                                    " A<int,3> a2 ; "
                                    "} "
                                    "class A<int,2> "
                                    "{ int ar [ 2 ] ; } ; "
                                    "class A<int,3> "
                                    "{ int ar [ 3 ] ; } ;";
            ASSERT_EQUALS(expected, tok(code));
        }
        {
            const char code[] = "template <class T, int n1=3, int n2=2>\n"
                                "class A\n"
                                "{ T ar[n1+n2]; };\n"
                                "\n"
                                "void f()\n"
                                "{\n"
                                "    A<int> a1;\n"
                                "    A<int,3> a2;\n"
                                "}\n";

            const char expected[] = "class A<int,3,2> ; "
                                    "void f ( ) "
                                    "{"
                                    " A<int,3,2> a1 ;"
                                    " A<int,3,2> a2 ; "
                                    "} "
                                    "class A<int,3,2> "
                                    "{ int ar [ 3 + 2 ] ; } ;";
            ASSERT_EQUALS(expected, tok(code));
        }
        {
            const char code[] = "template <class T, int n=3>\n"
                                "class A\n"
                                "{ T ar[n]; };\n"
                                "\n"
                                "void f()\n"
                                "{\n"
                                "    A<int,(int)2> a1;\n"
                                "    A<int> a2;\n"
                                "}\n";
            const char expected[] = "class A<int,2> ; "
                                    "class A<int,3> ; "
                                    "void f ( ) "
                                    "{ "
                                    "A<int,2> a1 ; "
                                    "A<int,3> a2 ; "
                                    "} "
                                    "class A<int,2> "
                                    "{ int ar [ 2 ] ; } ; "
                                    "class A<int,3> "
                                    "{ int ar [ 3 ] ; } ;";
            ASSERT_EQUALS(expected, tok(code));
        }
        {
            const char code[] = "class A { }; "
                                "template<class T> class B { }; "
                                "template<class T1, class T2 = B<T1>> class C { }; "
                                "template<class T1 = A, typename T2 = B<A>> class D { };\n";
            ASSERT_EQUALS("class A { } ; "
                          "template < class T > class B { } ; "
                          "template < class T1 , class T2 = B < T1 > > class C { } ; "
                          "template < class T1 = A , typename T2 = B < A > > class D { } ;", tok(code));
        }
        {
            // #7548
            const char code[] = "template<class T, class U> class DefaultMemory {};\n"
                                "template<class Key, class Val, class Mem=DefaultMemory<Key,Val> > class thv_table_c  {};\n"
                                "thv_table_c<void *,void *> id_table_m;\n";
            const char exp[] = "template < class T , class U > class DefaultMemory { } ; "
                               "class thv_table_c<void*,void*,DefaultMemory<void*,void*>> ; "
                               "thv_table_c<void*,void*,DefaultMemory<void*,void*>> id_table_m ; "
                               "class thv_table_c<void*,void*,DefaultMemory<void*,void*>> { } ;";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            // #8890
            const char code[] = "template <typename = void> struct a {\n"
                                "  void c();\n"
                                "};\n"
                                "void f() {\n"
                                "  a<> b;\n"
                                "  b.a<>::c();\n"
                                "}\n";
            ASSERT_EQUALS("struct a<void> ; "
                          "void f ( ) { "
                          "a<void> b ; "
                          "b . a<void> :: c ( ) ; "
                          "} "
                          "struct a<void> { "
                          "void c ( ) ; "
                          "} ;", tok(code));
        }
        {
            // #8890
            const char code[] = "template< typename T0 = void > class A;\n"
                                "template<>\n"
                                "class A< void > {\n"
                                "    public:\n"
                                "        A() { }\n"
                                "        ~A() { }\n"
                                "        void Print() { std::cout << \"A\" << std::endl; }\n"
                                "};\n"
                                "class B : public A<> {\n"
                                "    public:\n"
                                "        B() { }\n"
                                "        ~B() { }\n"
                                "};\n"
                                "int main( int argc, char* argv[] ) {\n"
                                "    B b;\n"
                                "    b.A<>::Print();\n"
                                "    return 0;\n"
                                "}\n";
            ASSERT_EQUALS("class A<void> ; "
                          "template < typename T0 > class A ; "
                          "class A<void> { "
                          "public: "
                          "A<void> ( ) { } "
                          "~ A<void> ( ) { } "
                          "void Print ( ) { std :: cout << \"A\" << std :: endl ; } "
                          "} ; "
                          "class B : public A<void> { "
                          "public: "
                          "B ( ) { } "
                          "~ B ( ) { } "
                          "} ; "
                          "int main ( int argc , char * argv [ ] ) { "
                          "B b ; "
                          "b . A<void> :: Print ( ) ; "
                          "return 0 ; "
                          "}", tok(code));
        }
        {
            // #14975
            const char code[] = "template <typename T, int N>\n"
                                "struct I;\n"
                                "template <typename T,\n"
                                "    int N = (sizeof(T) > 8 ? 8 : sizeof(T))>\n"
                                "    struct A {\n"
                                "    I<T, N> begin() { return I<T, N>(this); }\n"
                                "};\n"
                                "template <typename T, int N>\n"
                                "struct I {\n"
                                "    I(A<T, N>* a);\n"
                                "    A<T, N>* p;\n"
                                "};\n"
                                "template <typename T, int N>\n"
                                "inline I<T, N>::I(A<T, N>* a) : p(a) {}\n"
                                "void f() { A<X> x; }\n";
            ASSERT_EQUALS(
                "template < typename T , int N > struct I ; "
                "struct A<X,(sizeof(X)>8?8:sizeof(X))> ; "
                "template < typename T , int N > struct I { "
                "I ( A < T , N > * a ) ; "
                "A < T , N > * p ; "
                "} ; "
                "I<X,(sizeof(X)>8?8:sizeof(X))> :: I<X,(sizeof(X)>8?8:sizeof(X))> ( A < X , ( sizeof ( X ) > 8 ? 8 : sizeof ( X ) ) > * a ) ; "
                "void f ( ) { "
                "A<X,(sizeof(X)>8?8:sizeof(X))> x ; "
                "} "
                "struct A<X,(sizeof(X)>8?8:sizeof(X))> { "
                "I<X,(sizeof(X)>8?8:sizeof(X))> begin ( ) { return I<X,(sizeof(X)>8?8:sizeof(X))> ( this ) ; } "
                "} ; "
                "I<X,(sizeof(X)>8?8:sizeof(X))> :: I<X,(sizeof(X)>8?8:sizeof(X))> ( A < X , ( sizeof ( X ) > 8 ? 8 : sizeof ( X ) ) > * a ) : p ( a ) { }",
                tok(code));
        }
        {
            // #15399 don't crash
            const char code[] = "template <typename T, typename = void>\n"
                                "struct S {\n"
                                "    template <typename U>\n"
                                "    static void c(const U &) {\n"
                                "    }\n"
                                "};\n"
                                "template <typename T>\n"
                                "struct E {\n"
                                "    void f() const {\n"
                                "        s(T());\n"
                                "    }\n"
                                "    template <typename U>\n"
                                "    void s(const U &u) {\n"
                                "        S<T>::c(u);\n"
                                "    }\n"
                                "};\n"
                                "E<bool> e;\n";
            ASSERT_EQUALS(
                "struct S<bool,void> ; "
                "struct E<bool> ; "
                "E<bool> e ; "
                "struct E<bool> { "
                "void f ( ) const { "
                "s<bool> ( bool ( ) ) ; "
                "} "
                "void s<bool> ( const bool & u ) ; "
                "} ; "
                "void E<bool> :: s<bool> ( const bool & u ) { "
                "S<bool,void> :: c<bool> ( u ) ; "
                "} "
                "struct S<bool,void> { "
                "static void c<bool> ( const bool & ) ; "
                "} ; "
                "void S<bool,void> :: c<bool> ( const bool & ) { }",
                tok(code));
        }
    }

    void template_forward_declared_default_parameter() {
        {
            const char code[] = "template <class T, int n=3> class A;\n"
                                "template <class T, int n>\n"
                                "class A\n"
                                "{ T ar[n]; };\n"
                                "\n"
                                "void f()\n"
                                "{\n"
                                "    A<int,2> a1;\n"
                                "    A<int> a2;\n"
                                "}\n";

            const char exp[] = "class A<int,2> ; "
                               "class A<int,3> ; "
                               "void f ( ) "
                               "{"
                               " A<int,2> a1 ;"
                               " A<int,3> a2 ; "
                               "} "
                               "class A<int,2> "
                               "{ int ar [ 2 ] ; } ; "
                               "class A<int,3> "
                               "{ int ar [ 3 ] ; } ;";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            const char code[] = "template <class, int = 3> class A;\n"
                                "template <class T, int n>\n"
                                "class A\n"
                                "{ T ar[n]; };\n"
                                "\n"
                                "void f()\n"
                                "{\n"
                                "    A<int,2> a1;\n"
                                "    A<int> a2;\n"
                                "}\n";

            const char exp[] = "class A<int,2> ; "
                               "class A<int,3> ; "
                               "void f ( ) "
                               "{"
                               " A<int,2> a1 ;"
                               " A<int,3> a2 ; "
                               "} "
                               "class A<int,2> "
                               "{ int ar [ 2 ] ; } ; "
                               "class A<int,3> "
                               "{ int ar [ 3 ] ; } ;";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            const char code[] = "template<typename Lhs, int TriangularPart = (int(Lhs::Flags) & LowerTriangularBit)>\n"
                                "struct ei_solve_triangular_selector;\n"
                                "template<typename Lhs, int UpLo>\n"
                                "struct ei_solve_triangular_selector<Lhs,UpLo> {\n"
                                "};\n"
                                "template<typename Lhs, int TriangularPart>\n"
                                "struct ei_solve_triangular_selector { };\n";

            const char exp[] = "template < typename Lhs , int TriangularPart = ( int ( Lhs :: Flags ) & LowerTriangularBit ) > "
                               "struct ei_solve_triangular_selector ; "
                               "template < typename Lhs , int UpLo > "
                               "struct ei_solve_triangular_selector < Lhs , UpLo > { "
                               "} ; "
                               "template < typename Lhs , int TriangularPart = ( int ( Lhs :: Flags ) & LowerTriangularBit ) > "
                               "struct ei_solve_triangular_selector { } ;";

            ASSERT_EQUALS(exp, tok(code));
        }
        { // #10432
            const char code[] = "template<int A = 128, class T = wchar_t>\n"
                                "class Foo;\n"
                                "template<int A, class T>\n"
                                "class Foo\n"
                                "{\n"
                                "public:\n"
                                "  T operator[](int Index) const;\n"
                                "};\n"
                                "template<int A, class T>\n"
                                "T Foo<A, T>::operator[](int Index) const\n"
                                "{\n"
                                "  return T{};\n"
                                "}\n"
                                "Foo<> f;\n";
            const char exp[] = "class Foo<128,wchar_t> ; Foo<128,wchar_t> f ; "
                               "class Foo<128,wchar_t> { public: wchar_t operator[] ( int Index ) const ; } ; "
                               "wchar_t Foo<128,wchar_t> :: operator[] ( int Index ) const { return wchar_t { } ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
    }

    void template_default_type() {
        const char code[] = "template <typename T, typename U=T>\n"
                            "class A\n"
                            "{\n"
                            "public:\n"
                            "  void foo() {\n"
                            "    int a;\n"
                            "    a = static_cast<U>(a);\n"
                            "  }\n"
                            "};\n"
                            "\n"
                            "template <typename T>\n"
                            "class B\n"
                            "{\n"
                            "protected:\n"
                            "  A<int> a;\n"
                            "};\n"
                            "\n"
                            "class C\n"
                            "  : public B<int>\n"
                            "{\n"
                            "};\n";

        (void)tok(code);

        //ASSERT_EQUALS("[file1.cpp:15]: (error) Internal error: failed to instantiate template. The checking continues anyway.\n", errout_str());
        ASSERT_EQUALS("", errout_str());
    }

    void template_typename() {
        {
            const char code[] = "template <class T>\n"
                                "void foo(typename T::t *)\n"
                                "{ }\n";

            // The expected result..
            const char expected[] = "template < class T > void foo ( T :: t * ) { }";
            ASSERT_EQUALS(expected, tok(code));
        }

        {
            const char code[] = "void f() {\n"
                                "    x(sizeof typename);\n"
                                "    type = 0;\n"
                                "}\n";

            ASSERT_EQUALS("void f ( ) { x ( sizeof ( typename ) ) ; type = 0 ; }", tok(code));
        }
    }

    void template_constructor() {
        // #3152 - if template constructor is removed then there might be
        //         "no constructor" false positives
        const char code[] = "class Fred {\n"
                            "    template<class T> explicit Fred(T t) { }\n"
                            "};\n";
        ASSERT_EQUALS("class Fred { template < class T > explicit Fred ( T t ) { } } ;", tok(code));

        // #3532
        const char code2[] = "class Fred {\n"
                             "    template<class T> Fred(T t) { }\n"
                             "};\n";
        ASSERT_EQUALS("class Fred { template < class T > Fred ( T t ) { } } ;", tok(code2));
    }

    void syntax_error_templates_1() {
        // ok code.. using ">" for a comparison
        ASSERT_NO_THROW(tok("x<y>z> xyz;\n"));
        ASSERT_EQUALS("", errout_str());

        // ok code
        ASSERT_NO_THROW(tok("template<class T> operator<(T a, T b) { }\n"));
        ASSERT_EQUALS("", errout_str());

        // ok code (ticket #1984)
        ASSERT_NO_THROW(tok("void f(a) int a;\n"
                            "{ ;x<y; }\n"));
        ASSERT_EQUALS("", errout_str());

        // ok code (ticket #1985)
        ASSERT_NO_THROW(tok("void f()\n"
                            "{ try { ;x<y; } }\n"));
        ASSERT_EQUALS("", errout_str());

        // ok code (ticket #3183)
        ASSERT_NO_THROW(tok("MACRO(({ i < x }))\n"));
        ASSERT_EQUALS("", errout_str());

        // bad code.. missing ">"
        ASSERT_THROW_INTERNAL(tok("x<y<int> xyz;\n"), SYNTAX);

        // bad code
        ASSERT_THROW_INTERNAL(tok("typedef\n"
                                  "    typename boost::mpl::if_c<\n"
                                  "          _visitableIndex < boost::mpl::size< typename _Visitables::ConcreteVisitables >::value\n"
                                  "          , ConcreteVisitable\n"
                                  "          , Dummy< _visitableIndex >\n"
                                  "    >::type ConcreteVisitableOrDummy;\n"), SYNTAX);

        // code is ok, don't show syntax error
        ASSERT_NO_THROW(tok("struct A {int a;int b};\n"
                            "class Fred {"
                            "public:\n"
                            "    Fred() : a({1,2}) {\n"
                            "        for (int i=0;i<6;i++);\n" // <- no syntax error
                            "    }\n"
                            "private:\n"
                            "    A a;\n"
                            "};\n"));
        ASSERT_EQUALS("", errout_str());

        //both of these should work but in cppcheck 2.1 only the first option will work (ticket #9843)
        {
            const std::string expected = "template < long Num > constexpr bool foo < bar < Num > > = true ;";
            ASSERT_EQUALS(expected,
                          tok("template <long Num>\n"
                              "constexpr bool foo<bar<Num> > = true;\n"));
            ASSERT_EQUALS("", errout_str());
            ASSERT_EQUALS(expected,
                          tok("template <long Num>\n"
                              "constexpr bool foo<bar<Num>> = true;\n"));
            ASSERT_EQUALS("", errout_str());
        }
    }

    void template_member_ptr() { // Ticket #5786 (segmentation fault)
        (void)tok("struct A {};\n"
                  "struct B {\n"
                  "template <void (A::*)() const> struct BB {};\n"
                  "template <bool BT> static bool foo(int) { return true; }\n"
                  "void bar() { bool b = foo<true>(0); }\n"
                  "};\n");
        (void)tok("struct A {};\n"
                  "struct B {\n"
                  "template <void (A::*)() volatile> struct BB {};\n"
                  "template <bool BT> static bool foo(int) { return true; }\n"
                  "void bar() { bool b = foo<true>(0); }\n"
                  "};\n");
        (void)tok("struct A {};\n"
                  "struct B {\n"
                  "template <void (A::*)() const volatile> struct BB {};\n"
                  "template <bool BT> static bool foo(int) { return true; }\n"
                  "void bar() { bool b = foo<true>(0); }\n"
                  "};\n");
        (void)tok("struct A {};\n"
                  "struct B {\n"
                  "template <void (A::*)() volatile const> struct BB {};\n"
                  "template <bool BT> static bool foo(int) { return true; }\n"
                  "void bar() { bool b = foo<true>(0); }\n"
                  "};\n");
    }

    void template_namespace_1() {
        // #6570
        const char code[] = "namespace {\n"
                            "  template<class T> void Fred(T value) { }\n"
                            "}\n"
                            "Fred<int>(123);\n";
        ASSERT_EQUALS("namespace { "
                      "void Fred<int> ( int value ) ; "
                      "} "
                      "Fred<int> ( 123 ) ; "
                      "void Fred<int> ( int value ) { }", tok(code));
    }

    void template_namespace_2() {
        // #8283
        const char code[] = "namespace X {\n"
                            "  template<class T> struct S { };\n"
                            "}\n"
                            "X::S<int> s;\n";
        ASSERT_EQUALS("namespace X { "
                      "struct S<int> ; "
                      "} "
                      "X :: S<int> s ; "
                      "struct X :: S<int> { } ;", tok(code));
    }

    void template_namespace_3() {
        const char code[] = "namespace test16 {\n"
                            "  template <class T> struct foo {\n"
                            "    static void *bar();\n"
                            "  };\n"
                            "  void *test() { return foo<int>::bar(); }\n"
                            "}\n";
        ASSERT_EQUALS("namespace test16 {"
                      " struct foo<int> ;"
                      " void * test ( ) {"
                      " return foo<int> :: bar ( ) ;"
                      " } "
                      "} "
                      "struct test16 :: foo<int> {"
                      " static void * bar ( ) ; "
                      "} ;", tok(code));
    }

    void template_namespace_4() {
        const char code[] = "namespace foo {\n"
                            "  template<class T> class A { void dostuff() {} };\n"
                            "  struct S : public A<int> {\n"
                            "    void f() {\n"
                            "      A<int>::dostuff();\n"
                            "    }\n"
                            "  };\n"
                            "}\n";
        ASSERT_EQUALS("namespace foo {"
                      " class A<int> ;"
                      " struct S : public A<int> {"
                      " void f ( ) {"
                      " A<int> :: dostuff ( ) ;"
                      " }"
                      " } ; "
                      "} "
                      "class foo :: A<int> { void dostuff ( ) { } } ;", tok(code));
    }

    void template_namespace_5() {
        const char code[] = "template<class C> struct S {};\n"
                            "namespace X { S<int> s; }\n";
        ASSERT_EQUALS("struct S<int> ; "
                      "namespace X { S<int> s ; } "
                      "struct S<int> { } ;", tok(code));
    }

    void template_namespace_6() {
        const char code[] = "namespace NS {\n"
                            "template <typename T> union C {\n"
                            "  char dummy[sizeof(T)];\n"
                            "  T value;\n"
                            "  C();\n"
                            "  ~C();\n"
                            "  C(const C &);\n"
                            "  C & operator = (const C &);\n"
                            "};\n"
                            "}\n"
                            "NS::C<int> intC;\n"
                            "template <typename T> NS::C<T>::C() {}\n"
                            "template <typename T> NS::C<T>::~C() {}\n"
                            "template <typename T> NS::C<T>::C(const NS::C<T> &) {}\n"
                            "template <typename T> NS::C<T> & NS::C<T>::operator=(const NS::C<T> &) {}\n";
        ASSERT_EQUALS("namespace NS { "
                      "union C<int> ; "
                      "} "
                      "NS :: C<int> intC ; union NS :: C<int> { "
                      "char dummy [ sizeof ( int ) ] ; "
                      "int value ; "
                      "C<int> ( ) ; "
                      "~ C<int> ( ) ; "
                      "C<int> ( const NS :: C<int> & ) ; "
                      "NS :: C<int> & operator= ( const NS :: C<int> & ) ; "
                      "} ; "
                      "NS :: C<int> :: C<int> ( ) { } "
                      "NS :: C<int> :: ~ C<int> ( ) { } "
                      "NS :: C<int> :: C<int> ( const NS :: C<int> & ) { } "
                      "NS :: C<int> & NS :: C<int> :: operator= ( const NS :: C<int> & ) { }", tok(code));
    }

    void template_namespace_7() { // #8768
        const char code[] = "namespace N1 {\n"
                            "namespace N2 {\n"
                            "    struct C { };\n"
                            "    template <class T> struct CT { };\n"
                            "    C c1;\n"
                            "    CT<int> ct1;\n"
                            "}\n"
                            "N2::C c2;\n"
                            "N2::CT<int> ct2;\n"
                            "}\n"
                            "N1::N2::C c3;\n"
                            "N1::N2::CT<int> ct3;\n";
        ASSERT_EQUALS("namespace N1 { "
                      "namespace N2 { "
                      "struct C { } ; "
                      "struct CT<int> ; "
                      "C c1 ; "
                      "CT<int> ct1 ; "
                      "} "
                      "N2 :: C c2 ; "
                      "N2 :: CT<int> ct2 ; "
                      "} "
                      "N1 :: N2 :: C c3 ; "
                      "N1 :: N2 :: CT<int> ct3 ; struct N1 :: N2 :: CT<int> { } ;", tok(code));
    }

    void template_namespace_8() { // #8768
        const char code[] = "namespace NS1 {\n"
                            "namespace NS2 {\n"
                            "    template <typename T>\n"
                            "    struct Fred {\n"
                            "        Fred();\n"
                            "        Fred(const Fred &);\n"
                            "        Fred & operator = (const Fred &);\n"
                            "        ~Fred();\n"
                            "    };\n"
                            "    template <typename T>\n"
                            "    Fred<T>::Fred() { }\n"
                            "    template <typename T>\n"
                            "    Fred<T>::Fred(const Fred<T> & f) { }\n"
                            "    template <typename T>\n"
                            "    Fred<T> & Fred<T>::operator = (const Fred<T> & f) { }\n"
                            "    template <typename T>\n"
                            "    Fred<T>::~Fred() { }\n"
                            "}\n"
                            "}\n"
                            "NS1::NS2::Fred<int> fred;\n";
        ASSERT_EQUALS("namespace NS1 { "
                      "namespace NS2 { "
                      "struct Fred<int> ; "
                      "} "
                      "} "
                      "NS1 :: NS2 :: Fred<int> fred ; struct NS1 :: NS2 :: Fred<int> { "
                      "Fred<int> ( ) ; "
                      "Fred<int> ( const NS1 :: NS2 :: Fred<int> & ) ; "
                      "NS1 :: NS2 :: Fred<int> & operator= ( const NS1 :: NS2 :: Fred<int> & ) ; "
                      "~ Fred<int> ( ) ; "
                      "} ; "
                      "NS1 :: NS2 :: Fred<int> :: Fred<int> ( ) { } "
                      "NS1 :: NS2 :: Fred<int> :: Fred<int> ( const NS1 :: NS2 :: Fred<int> & f ) { } "
                      "NS1 :: NS2 :: Fred<int> & NS1 :: NS2 :: Fred<int> :: operator= ( const NS1 :: NS2 :: Fred<int> & f ) { } "
                      "NS1 :: NS2 :: Fred<int> :: ~ Fred<int> ( ) { }", tok(code));
    }

    void template_namespace_9() {
        const char code[] = "namespace NS {\n"
                            "template<int type> struct Barney;\n"
                            "template<> struct Barney<1> { };\n"
                            "template<int type>\n"
                            "class Fred {\n"
                            "public:\n"
                            "  Fred();\n"
                            "private:\n"
                            "  Barney<type> m_data;\n"
                            "};\n"
                            "template class Fred<1>;\n"
                            "}\n";
        ASSERT_EQUALS("namespace NS { "
                      "struct Barney<1> ; "
                      "template < int type > struct Barney ; "
                      "struct Barney<1> { } ; "
                      "class Fred<1> ; "
                      "} "
                      "class NS :: Fred<1> { "
                      "public: "
                      "Fred<1> ( ) ; "
                      "private: "
                      "Barney<1> m_data ; "
                      "} ;", tok(code));
    }

    void template_namespace_10() {
        const char code[] = "namespace NS1 {\n"
                            "namespace NS2 {\n"
                            "template<class T>\n"
                            "class Fred {\n"
                            "    T * t;\n"
                            "public:\n"
                            "    Fred<T>() : t(nullptr) {}\n"
                            "};\n"
                            "}\n"
                            "}\n"
                            "NS1::NS2::Fred<int> fred;\n";
        ASSERT_EQUALS("namespace NS1 { "
                      "namespace NS2 { "
                      "class Fred<int> ; "
                      "} "
                      "} "
                      "NS1 :: NS2 :: Fred<int> fred ; class NS1 :: NS2 :: Fred<int> "
                      "{ "
                      "int * t ; "
                      "public: "
                      "Fred<int> ( ) : t ( nullptr ) { } "
                      "} ;", tok(code));
    }

    void template_namespace_11() {// #7145
        const char code[] = "namespace MyNamespace {\n"
                            "class TestClass {\n"
                            "public:\n"
                            "    TestClass() {\n"
                            "        SomeFunction();\n"
                            "        TemplatedMethod< int >( 0 );\n"
                            "    }\n"
                            "    void SomeFunction() { }\n"
                            "private:\n"
                            "    template< typename T > T TemplatedMethod(T);\n"
                            "};\n"
                            "template< typename T > T TestClass::TemplatedMethod(T t) { return t; }\n"
                            "}\n";
        ASSERT_EQUALS("namespace MyNamespace { "
                      "class TestClass { "
                      "public: "
                      "TestClass ( ) { "
                      "SomeFunction ( ) ; "
                      "TemplatedMethod<int> ( 0 ) ; "
                      "} "
                      "void SomeFunction ( ) { } "
                      "private: "
                      "int TemplatedMethod<int> ( int ) ; "
                      "} ; "
                      "} int MyNamespace :: TestClass :: TemplatedMethod<int> ( int t ) { return t ; }", tok(code));
    }

    void template_namespace_12() {
        const char code[] = "struct S {};\n" // #13444
                            "namespace N {\n"
                            "    template<>\n"
                            "    struct hash<S> {};\n"
                            "}\n"
                            "struct T {\n"
                            "    T(int i) : hash(i) {}\n"
                            "    int hash;\n"
                            "};\n";
        ASSERT_EQUALS("struct S { } ; "
                      "namespace N { "
                      "struct hash<S> { } ; "
                      "} "
                      "struct T { "
                      "T ( int i ) : hash ( i ) { } "
                      "int hash ; "
                      "} ;",
                      tok(code));
    }

    void template_namespace_13() {
        const char code[] = "namespace N {\n" // #13593
                            "    template<typename T>\n"
                            "    struct S {\n"
                            "        using U = T*;\n"
                            "    };\n"
                            "}\n"
                            "::N::S<int>::U u;\n";
        ASSERT_EQUALS("namespace N { "
                      "struct S<int> ; "
                      "} "
                      "int * u ; "
                      "struct N :: S<int> { } ;",
                      tok(code));
    }

    void template_pointer_type() {
        const char code[] = "template<class T> void foo(const T x) {}\n"
                            "void bar() { foo<int*>(0); }\n";
        ASSERT_EQUALS("void foo<int*> ( int * const x ) ; "
                      "void bar ( ) { foo<int*> ( 0 ) ; } "
                      "void foo<int*> ( int * const x ) { }", tok(code));
    }

    void template_array_type() {
        ASSERT_EQUALS("void foo<int[]> ( int [ ] x ) ; "
                      "void bar ( ) { int y [ 3 ] ; foo<int[]> ( y ) ; } "
                      "void foo<int[]> ( int [ ] x ) { }",
                      tok("template <class T> void foo(T x) {};\n"
                          "void bar() {\n"
                          "  int y[3];\n"
                          "  foo<int[]>(y);\n"
                          "}\n"));
        ASSERT_EQUALS("struct A<int[2]> ; "
                      "A<int[2]> y ; "
                      "struct A<int[2]> { int [ 2 ] x ; } ;",
                      tok("template <class T> struct A { T x; };\n"
                          "A<int[2]> y;\n"));

        // Previously resulted in:
        //   test.cpp:2:33: error: Syntax Error: AST broken, binary operator '>' doesn't have two operands. [internalAstError]
        ASSERT_EQUALS("struct A<B<int>[]> ; "
                      "struct B<B<int>> ; "
                      "struct C<B<int>> ; "
                      "C<B<int>> y ; "
                      "struct C<B<int>> : B<B<int>> { } ; "
                      "struct B<B<int>> { A<B<int>[]> x ; } ; "
                      "struct A<B<int>[]> { } ;",
                      tok("template <class  > struct A {};\n"
                          "template <class T> struct B { A<T[]> x; };\n"
                          "template <class T> struct C : B<T> {};\n"
                          "C<B<int>> y;\n"));
    }

    template<size_t size>
    unsigned int templateParameters(const char (&data)[size]) {
        TokenList tokenlist{settings, Standards::Language::CPP};
        tokenlist.appendFileIfNew("test.cpp");
        if (!tokenlist.createTokensFromString(data))
            return false;
        TokenizerTest tokenizer(std::move(tokenlist), *this);
        tokenizer.createLinks();
        tokenizer.splitTemplateRightAngleBrackets(false);

        for (const Token *tok1 = tokenizer.tokens(); tok1; tok1 = tok1->next()) {
            if (tok1->str() == "var1")
                (const_cast<Token *>(tok1))->varId(1);
        }

        return TemplateSimplifier::templateParameters(tokenizer.tokens()->next());
    }

    void templateParameters() {
        // Test that the function TemplateSimplifier::templateParameters works
        ASSERT_EQUALS(1U, templateParameters("X<struct C> x;\n"));
        ASSERT_EQUALS(1U, templateParameters("X<union C> x;\n"));
        ASSERT_EQUALS(1U, templateParameters("X<const int> x;\n"));
        ASSERT_EQUALS(1U, templateParameters("X<int const *> x;\n"));
        ASSERT_EQUALS(1U, templateParameters("X<const struct C> x;\n"));
        ASSERT_EQUALS(0U, templateParameters("X<len>>x;\n"));
        ASSERT_EQUALS(1U, templateParameters("X<typename> x;\n"));
        ASSERT_EQUALS(0U, templateParameters("X<...> x;\n"));
        ASSERT_EQUALS(0U, templateParameters("X<class T...> x;\n")); // Invalid syntax
        ASSERT_EQUALS(1U, templateParameters("X<class... T> x;\n"));
        ASSERT_EQUALS(0U, templateParameters("X<class, typename T...> x;\n")); // Invalid syntax
        ASSERT_EQUALS(2U, templateParameters("X<class, typename... T> x;\n"));
        ASSERT_EQUALS(2U, templateParameters("X<int(&)(), class> x;\n"));
        ASSERT_EQUALS(3U, templateParameters("X<char, int(*)(), bool> x;\n"));
        ASSERT_EQUALS(1U, templateParameters("X<int...> x;\n"));
        ASSERT_EQUALS(2U, templateParameters("X<class, typename...> x;\n"));
        ASSERT_EQUALS(2U, templateParameters("X<1, T> x;\n"));
        ASSERT_EQUALS(1U, templateParameters("X<T[]> x;\n"));
        ASSERT_EQUALS(1U, templateParameters("X<T[2]> x;\n"));
        ASSERT_EQUALS(1U, templateParameters("X<i == 0> x;\n"));
        ASSERT_EQUALS(2U, templateParameters("X<int, i>=0> x;\n"));
        ASSERT_EQUALS(3U, templateParameters("X<int, i>=0, i - 2> x;\n"));
        ASSERT_EQUALS(0U, templateParameters("var1<1> x;\n"));
        ASSERT_EQUALS(0U, templateParameters("X<1>2;\n"));
        ASSERT_EQUALS(2U, templateParameters("template<typename...B,typename=SameSize<B...>> x;\n"));
        ASSERT_EQUALS(2U, templateParameters("template<typename...B,typename=SameSize<B...> > x;\n"));
        ASSERT_EQUALS(1U, templateParameters("template<template<typename>...Foo> x;\n"));
        ASSERT_EQUALS(1U, templateParameters("template<template<typename>> x;\n"));
        ASSERT_EQUALS(1U, templateParameters("template<template<template<typename>>> x;\n"));
        ASSERT_EQUALS(1U, templateParameters("template<template<template<template<typename>>>> x;\n"));
        ASSERT_EQUALS(1U, templateParameters("template<template<template<template<template<typename>>>>> x;\n"));
        ASSERT_EQUALS(2U, templateParameters("template<template<typename>,int> x;\n"));
        ASSERT_EQUALS(2U, templateParameters("template<template<template<typename>>,int> x;\n"));
        ASSERT_EQUALS(2U, templateParameters("template<template<template<template<typename>>>,int> x;\n"));
        ASSERT_EQUALS(2U, templateParameters("template<template<template<template<template<typename>>>>,int> x;\n"));
        ASSERT_EQUALS(2U, templateParameters("template<template<typename>...Foo,template<template<template<typename>>>> x;\n"));
        ASSERT_EQUALS(3U, templateParameters("template<template<typename>...Foo,int,template<template<template<typename>>>> x;\n"));
        ASSERT_EQUALS(4U, templateParameters("template<template<typename>...Foo,int,template<template<template<typename>>>,int> x;\n"));
        ASSERT_EQUALS(2U, templateParameters("template<typename S, enable_if_t<(is_compile_string<S>::value), int>> void i(S s);\n"));
        ASSERT_EQUALS(2U, templateParameters("template<typename c, b<(c::d), int>> void e();\n"));
        ASSERT_EQUALS(3U, templateParameters("template <class T, class... Args, class Tup = std::tuple<Args&...>> constexpr void f() {}\n")); // #11351
        ASSERT_EQUALS(3U, templateParameters("template <class T, class... Args, class Tup = std::tuple<Args&&...>> void f() {}\n"));
        ASSERT_EQUALS(3U, templateParameters("template <class T, class... Args, class Tup = std::tuple<Args*...>> void f() {}\n"));
        ASSERT_EQUALS(1U, templateParameters("S<4 < sizeof(uintptr_t)> x;\n"));
        ASSERT_EQUALS(2U, templateParameters("template <typename... Ts, typename = std::enable_if_t<std::is_same<Ts..., int>::value>> void g() {}\n")); // #11915
        ASSERT_EQUALS(1U, templateParameters("S<N::M<O<\"A\"_I>>> s;\n")); // #10837
    }

    // Helper function to unit test TemplateSimplifier::getTemplateNamePosition
    template<size_t size>
    int templateNamePositionHelper(const char (&data)[size], unsigned offset = 0) {
        TokenList tokenlist{settings, Standards::Language::CPP};

        tokenlist.appendFileIfNew("test.cpp");
        if (!tokenlist.createTokensFromString(data))
            return false;
        TokenizerTest tokenizer(std::move(tokenlist), *this);
        tokenizer.createLinks();
        tokenizer.splitTemplateRightAngleBrackets(false);

        const Token *_tok = tokenizer.tokens();
        for (unsigned i = 0; i < offset; ++i)
            _tok = _tok->next();
        return tokenizer.mTemplateSimplifier->getTemplateNamePosition(_tok);
    }

    void templateNamePosition() {
        // Template class
        ASSERT_EQUALS(2, templateNamePositionHelper("template<class T> class A {};\n", 4));
        ASSERT_EQUALS(2, templateNamePositionHelper("template<class T> struct A {};\n", 4));
        ASSERT_EQUALS(2, templateNamePositionHelper("template<class T> class A : B {};\n", 4));
        ASSERT_EQUALS(2, templateNamePositionHelper("template<class T> struct A : B {};\n", 4));
        // Template function definitions
        ASSERT_EQUALS(2, templateNamePositionHelper("template<class T> unsigned foo() { return 0; }\n", 4));
        ASSERT_EQUALS(3, templateNamePositionHelper("template<class T> unsigned* foo() { return 0; }\n", 4));
        ASSERT_EQUALS(4, templateNamePositionHelper("template<class T> unsigned** foo() { return 0; }\n", 4));

        ASSERT_EQUALS(3, templateNamePositionHelper("template<class T> const unsigned foo() { return 0; }\n", 4));
        ASSERT_EQUALS(4, templateNamePositionHelper("template<class T> const unsigned& foo() { return 0; }\n", 4));
        ASSERT_EQUALS(5, templateNamePositionHelper("template<class T> const unsigned** foo() { return 0; }\n", 4));

        ASSERT_EQUALS(4, templateNamePositionHelper("template<class T> std::string foo() { static str::string str; return str; }\n", 4));
        ASSERT_EQUALS(5, templateNamePositionHelper("template<class T> std::string & foo() { static str::string str; return str; }\n", 4));
        ASSERT_EQUALS(6, templateNamePositionHelper("template<class T> const std::string & foo() { static str::string str; return str; }\n", 4));

        ASSERT_EQUALS(9, templateNamePositionHelper("template<class T> std::map<int, int> foo() { static std::map<int, int> m; return m; }\n", 4));
        ASSERT_EQUALS(10, templateNamePositionHelper("template<class T> std::map<int, int> & foo() { static std::map<int, int> m; return m; }\n", 4));
        ASSERT_EQUALS(11, templateNamePositionHelper("template<class T> const std::map<int, int> & foo() { static std::map<int, int> m; return m; }\n", 4));
        // Class template members
        ASSERT_EQUALS(4, templateNamePositionHelper(
                          "class A { template<class T> unsigned foo(); };\n"
                          "template<class T> unsigned A::foo() { return 0; }\n", 19));
        ASSERT_EQUALS(5, templateNamePositionHelper(
                          "class A { template<class T> const unsigned foo(); };\n"
                          "template<class T> const unsigned A::foo() { return 0; }\n", 20));
        ASSERT_EQUALS(7, templateNamePositionHelper(
                          "class A { class B { template<class T> const unsigned foo(); }; } ;\n"
                          "template<class T> const unsigned A::B::foo() { return 0; }\n", 25));
        ASSERT_EQUALS(8, templateNamePositionHelper(
                          "class A { class B { template<class T> const unsigned * foo(); }; } ;\n"
                          "template<class T> const unsigned * A::B::foo() { return 0; }\n", 26));
        ASSERT_EQUALS(9, templateNamePositionHelper(
                          "class A { class B { template<class T> const unsigned ** foo(); }; } ;\n"
                          "template<class T> const unsigned ** A::B::foo() { return 0; }\n", 27));
        // Template class member
        ASSERT_EQUALS(6, templateNamePositionHelper(
                          "template<class T> class A { A(); };\n"
                          "template<class T> A<T>::A() {}\n", 18));
        ASSERT_EQUALS(8, templateNamePositionHelper(
                          "template<class T, class U> class A { A(); };\n"
                          "template<class T, class U> A<T, U>::A() {}\n", 24));
        ASSERT_EQUALS(7, templateNamePositionHelper(
                          "template<class T> class A { unsigned foo(); };\n"
                          "template<class T> unsigned A<T>::foo() { return 0; }\n", 19));
        ASSERT_EQUALS(9, templateNamePositionHelper(
                          "template<class T, class U> class A { unsigned foo(); };\n"
                          "template<class T, class U> unsigned A<T, U>::foo() { return 0; }\n", 25));
        ASSERT_EQUALS(12, templateNamePositionHelper(
                          "template<> unsigned A<int, v<char> >::foo() { return 0; }\n", 2));
    }

    // Helper function to unit test TemplateSimplifier::findTemplateDeclarationEnd
    template<size_t size>
    bool findTemplateDeclarationEndHelper(const char (&data)[size], const char pattern[], unsigned offset = 0) {
        TokenList tokenlist{settings, Standards::Language::CPP};
        if (!TokenListHelper::createTokensFromString(tokenlist, data, "test.cpp"))
            return false;
        TokenizerTest tokenizer(std::move(tokenlist), *this);
        tokenizer.createLinks();
        tokenizer.splitTemplateRightAngleBrackets(false);

        const Token *_tok = tokenizer.tokens();
        for (unsigned i = 0; i < offset; ++i)
            _tok = _tok->next();

        const Token *tok1 = TemplateSimplifier::findTemplateDeclarationEnd(_tok);

        return (tok1 == Token::findsimplematch(tokenizer.list.front(), pattern, strlen(pattern)));
    }

    void findTemplateDeclarationEnd() {
        ASSERT(findTemplateDeclarationEndHelper("template <typename T> class Fred { }; int x;\n", "; int x ;"));
        ASSERT(findTemplateDeclarationEndHelper("template <typename T> void Fred() { } int x;\n", "} int x ;"));
        ASSERT(findTemplateDeclarationEndHelper("template <typename T> int Fred = 0; int x;\n", "; int x ;"));
        ASSERT(findTemplateDeclarationEndHelper("template <typename T> constexpr auto func = [](auto x){ return T(x);}; int x;\n", "; int x ;"));
        ASSERT(findTemplateDeclarationEndHelper("template <class, class a> auto b() -> decltype(a{}.template b<void(int, int)>); int x;\n", "; int x ;"));
        ASSERT(findTemplateDeclarationEndHelper("template <class, class a> auto b() -> decltype(a{}.template b<void(int, int)>){} int x;\n", "} int x ;"));
        ASSERT(findTemplateDeclarationEndHelper("template <typename... f, c<h<e<typename f::d...>>::g>> void i(); int x;\n", "; int x ;"));
        ASSERT(findTemplateDeclarationEndHelper("template <typename... f, c<h<e<typename f::d...>>::g>> void i(){} int x;\n", "} int x ;"));
    }

    // Helper function to unit test TemplateSimplifier::getTemplateParametersInDeclaration
    template<size_t size>
    bool getTemplateParametersInDeclarationHelper(const char (&data)[size], const std::vector<std::string> & params) {
        TokenList tokenlist{settings, Standards::Language::CPP};

        if (!TokenListHelper::createTokensFromString(tokenlist, data, "test.cpp"))
            return false;
        TokenizerTest tokenizer(std::move(tokenlist), *this);
        tokenizer.createLinks();
        tokenizer.splitTemplateRightAngleBrackets(false);

        std::vector<const Token *> typeParametersInDeclaration;
        TemplateSimplifierTest::getTemplateParametersInDeclaration(tokenizer.tokens()->tokAt(2), typeParametersInDeclaration);

        if (params.size() != typeParametersInDeclaration.size())
            return false;

        for (size_t i = 0; i < typeParametersInDeclaration.size(); ++i) {
            if (typeParametersInDeclaration[i]->str() != params[i])
                return false;
        }
        return true;
    }

    void getTemplateParametersInDeclaration() {
        ASSERT(getTemplateParametersInDeclarationHelper("template<typename T> class Fred {};\n", std::vector<std::string> {"T"}));
        ASSERT(getTemplateParametersInDeclarationHelper("template<typename T=int> class Fred {};\n", std::vector<std::string> {"T"}));
        ASSERT(getTemplateParametersInDeclarationHelper("template<typename T,typename U> class Fred {};\n", std::vector<std::string> {"T","U"}));
        ASSERT(getTemplateParametersInDeclarationHelper("template<typename T,typename U=int> class Fred {};\n", std::vector<std::string> {"T","U"}));
        ASSERT(getTemplateParametersInDeclarationHelper("template<typename T=int,typename U=int> class Fred {};\n", std::vector<std::string> {"T","U"}));
    }

    void expandSpecialized1() {
        ASSERT_EQUALS("class A<int> { } ;", tok("template<> class A<int> {};\n"));
        ASSERT_EQUALS("class A<int> : public B { } ;", tok("template<> class A<int> : public B {};\n"));
        ASSERT_EQUALS("class A<int> { A<int> ( ) ; ~ A<int> ( ) ; } ;", tok("template<> class A<int> { A(); ~A(); };\n"));
        ASSERT_EQUALS("class A<int> { A<int> ( ) { } ~ A<int> ( ) { } } ;", tok("template<> class A<int> { A() {} ~A() {} };\n"));
        ASSERT_EQUALS("class A<int> { A<int> ( ) ; ~ A<int> ( ) ; } ; A<int> :: A<int> ( ) { } ~ A<int> :: A<int> ( ) { }",
                      tok("template<> class A<int> { A(); ~A(); }; A<int>::A() { } ~A<int>::A() {}\n"));
        ASSERT_EQUALS("class A<int> { A<int> ( ) ; A<int> ( const A<int> & ) ; A<int> foo ( ) ; } ; A<int> :: A<int> ( ) { } A<int> :: A<int> ( const A<int> & ) { } A<int> A<int> :: foo ( ) { A<int> a ; return a ; }",
                      tok("template<> class A<int> { A(); A(const A &) ; A foo(); }; A<int>::A() { } A<int>::A(const A &) { } A<int> A<int>::foo() { A a; return a; }\n"));
    }

    void expandSpecialized2() {
        {
            const char code[] = "template <>\n"
                                "class C<float> {\n"
                                "public:\n"
                                "   C() { }\n"
                                "   C(const C &) { }\n"
                                "   ~C() { }\n"
                                "   C & operator=(const C &) { return *this; }\n"
                                "};\n"
                                "C<float> b;\n";
            const char expected[] = "class C<float> { "
                                    "public: "
                                    "C<float> ( ) { } "
                                    "C<float> ( const C<float> & ) { } "
                                    "~ C<float> ( ) { } "
                                    "C<float> & operator= ( const C<float> & ) { return * this ; } "
                                    "} ; "
                                    "C<float> b ;";
            ASSERT_EQUALS(expected, tok(code));
        }
        {
            const char code[] = "template <>\n"
                                "class C<float> {\n"
                                "public:\n"
                                "   C() { }\n"
                                "   C(const C &) { }\n"
                                "   ~C() { }\n"
                                "   C & operator=(const C &) { return *this; }\n"
                                "};\n";
            const char expected[] = "class C<float> { "
                                    "public: "
                                    "C<float> ( ) { } "
                                    "C<float> ( const C<float> & ) { } "
                                    "~ C<float> ( ) { } "
                                    "C<float> & operator= ( const C<float> & ) { return * this ; } "
                                    "} ;";
            ASSERT_EQUALS(expected, tok(code));
        }
        {
            const char code[] = "template <>\n"
                                "class C<float> {\n"
                                "public:\n"
                                "   C();\n"
                                "   C(const C &);\n"
                                "   ~C();\n"
                                "   C & operator=(const C &);\n"
                                "};\n"
                                "C::C() { }\n"
                                "C::C(const C &) { }\n"
                                "C::~C() { }\n"
                                "C & C::operator=(const C &) { return *this; }\n"
                                "C<float> b;\n";
            const char expected[] = "class C<float> { "
                                    "public: "
                                    "C<float> ( ) ; "
                                    "C<float> ( const C<float> & ) ; "
                                    "~ C<float> ( ) ; "
                                    "C<float> & operator= ( const C<float> & ) ; "
                                    "} ; "
                                    "C<float> :: C<float> ( ) { } "
                                    "C<float> :: C<float> ( const C<float> & ) { } "
                                    "C<float> :: ~ C<float> ( ) { } "
                                    "C<float> & C<float> :: operator= ( const C<float> & ) { return * this ; } "
                                    "C<float> b ;";
            ASSERT_EQUALS(expected, tok(code));
        }
        {
            const char code[] = "template <>\n"
                                "class C<float> {\n"
                                "public:\n"
                                "   C();\n"
                                "   C(const C &);\n"
                                "   ~C();\n"
                                "   C & operator=(const C &);\n"
                                "};\n"
                                "C::C() { }\n"
                                "C::C(const C &) { }\n"
                                "C::~C() { }\n"
                                "C & C::operator=(const C &) { return *this; }\n";
            const char expected[] = "class C<float> { "
                                    "public: "
                                    "C<float> ( ) ; "
                                    "C<float> ( const C<float> & ) ; "
                                    "~ C<float> ( ) ; "
                                    "C<float> & operator= ( const C<float> & ) ; "
                                    "} ; "
                                    "C<float> :: C<float> ( ) { } "
                                    "C<float> :: C<float> ( const C<float> & ) { } "
                                    "C<float> :: ~ C<float> ( ) { } "
                                    "C<float> & C<float> :: operator= ( const C<float> & ) { return * this ; }";
            ASSERT_EQUALS(expected, tok(code));
        }
    }

    void expandSpecialized3() { // #8671
        const char code[] = "template <> struct OutputU16<unsigned char> final {\n"
                            "    explicit OutputU16(std::basic_ostream<unsigned char> &t) : outputStream_(t) {}\n"
                            "    void operator()(unsigned short) const;\n"
                            "private:\n"
                            "    std::basic_ostream<unsigned char> &outputStream_;\n"
                            "};\n";
        const char expected[] = "struct OutputU16<unsignedchar> { "
                                "explicit OutputU16<unsignedchar> ( std :: basic_ostream < unsigned char > & t ) : outputStream_ ( t ) { } "
                                "void operator() ( unsigned short ) const ; "
                                "private: "
                                "std :: basic_ostream < unsigned char > & outputStream_ ; "
                                "} ;";
        ASSERT_EQUALS(expected, tok(code));
    }

    void expandSpecialized4() {
        {
            const char code[] = "template<> class C<char> { };\n"
                                "map<int> m;\n";
            const char expected[] = "class C<char> { } ; "
                                    "map < int > m ;";
            ASSERT_EQUALS(expected, tok(code));
        }
        {
            const char code[] = "template<> class C<char> { };\n"
                                "map<int> m;\n"
                                "C<char> c;\n";
            const char expected[] = "class C<char> { } ; "
                                    "map < int > m ; "
                                    "C<char> c ;";
            ASSERT_EQUALS(expected, tok(code));
        }
        {
            const char code[] = "template<typename T> class C { };\n"
                                "template<> class C<char> { };\n"
                                "map<int> m;\n";
            const char expected[] = "class C<char> ; "
                                    "template < typename T > class C { } ; "
                                    "class C<char> { } ; "
                                    "map < int > m ;";
            ASSERT_EQUALS(expected, tok(code));
        }
        {
            const char code[] = "template<typename T> class C { };\n"
                                "template<> class C<char> { };\n"
                                "map<int> m;\n"
                                "C<int> i;\n";
            const char expected[] = "class C<char> ; "
                                    "class C<int> ; "
                                    "class C<char> { } ; "
                                    "map < int > m ; "
                                    "C<int> i ; "
                                    "class C<int> { } ;";
            ASSERT_EQUALS(expected, tok(code));
        }
        {
            const char code[] = "template<typename T> class C { };\n"
                                "template<> class C<char> { };\n"
                                "map<int> m;\n"
                                "C<int> i;\n"
                                "C<char> c;\n";
            const char expected[] = "class C<char> ; "
                                    "class C<int> ; "
                                    "class C<char> { } ; "
                                    "map < int > m ; "
                                    "C<int> i ; "
                                    "C<char> c ; "
                                    "class C<int> { } ;";
            ASSERT_EQUALS(expected, tok(code));
        }
        {
            const char code[] = "class A {};\n"
                                "template<typename T> struct B;\n"
                                "template<> struct B<A> {};\n"
                                "int f() {\n"
                                "    int B[1] = {};\n"
                                "    return B[0];\n"
                                "}\n";
            const char expected[] = "class A { } ; "
                                    "struct B<A> ; "
                                    "template < typename T > struct B ; "
                                    "struct B<A> { } ; "
                                    "int f ( ) { "
                                    "int B [ 1 ] = { } ; "
                                    "return B [ 0 ] ; "
                                    "}";
            ASSERT_EQUALS(expected, tok(code));
        }
    }

    void expandSpecialized5() {
        const char code[] = "template<typename T> class hash;\n" // #10494
                            "template<> class hash<int> {};\n"
                            "int f(int i) {\n"
                            "    int hash = i;\n"
                            "    const int a[2]{};\n"
                            "    return a[hash];\n"
                            "}\n";

        const char expected[] = "class hash<int> ; "
                                "template < typename T > class hash ; "
                                "class hash<int> { } ; "
                                "int f ( int i ) { "
                                "int hash ; hash = i ; "
                                "const int a [ 2 ] { } ; "
                                "return a [ hash ] ; "
                                "}";

        ASSERT_EQUALS(expected, tok(code));
    }

    void templateAlias1() {
        const char code[] = "template<class T, int N> struct Foo {};\n"
                            "template<class T> using Bar = Foo<T,3>;\n"
                            "Bar<int> b;\n";

        const char expected[] = "struct Foo<int,3> ; "
                                "Foo<int,3> b ; "
                                "struct Foo<int,3> { } ;";

        ASSERT_EQUALS(expected, tok(code));
    }

    void templateAlias2() {
        const char code[] = "namespace A { template<class T, int N> struct Foo {}; }\n"
                            "template<class T> using Bar = A::Foo<T,3>;\n"
                            "Bar<int> b;\n";

        const char expected[] = "namespace A { struct Foo<int,3> ; } "
                                "A :: Foo<int,3> b ; "
                                "struct A :: Foo<int,3> { } ;";

        ASSERT_EQUALS(expected, tok(code));
    }

    void templateAlias3() { // #8315
        const char code[] = "template <int> struct Tag {};\n"
                            "template <int ID> using SPtr = std::shared_ptr<void(Tag<ID>)>;\n"
                            "SPtr<0> s;\n";
        const char expected[] = "struct Tag<0> ; "
                                "std :: shared_ptr < void ( Tag<0> ) > s ; "
                                "struct Tag<0> { } ;";
        ASSERT_EQUALS(expected, tok(code));
    }

    void templateAlias4() { // #9070
        const char code[] = "template <class T>\n"
                            "using IntrusivePtr = boost::intrusive_ptr<T>;\n"
                            "template <class T> class Vertex { };\n"
                            "IntrusivePtr<Vertex<int>> p;\n";
        const char expected[] = "class Vertex<int> ; "
                                "boost :: intrusive_ptr < Vertex<int> > p ; "
                                "class Vertex<int> { } ;";
        ASSERT_EQUALS(expected, tok(code));
    }

    void templateAlias5() {
        const char code[] = "template<typename T> using A = int;\n"
                            "template<typename T> using B = T;\n"
                            "A<char> a;\n"
                            "B<char> b;\n";
        const char expected[] = "int a ; "
                                "char b ;";
        ASSERT_EQUALS(expected, tok(code));
    }

#define instantiateMatch(...) instantiateMatch_(__FILE__, __LINE__, __VA_ARGS__)
    template<size_t size>
    bool instantiateMatch_(const char* file, int line, const char (&code)[size], const std::size_t numberOfArguments, const char patternAfter[]) {
        SimpleTokenizer tokenizer(settings, *this);

        ASSERT_LOC(tokenizer.tokenize(code), file, line);

        return (TemplateSimplifierTest::instantiateMatch)(tokenizer.tokens(), numberOfArguments, false, patternAfter);
    }

    void instantiateMatchTest() {
        // Ticket #8175
        ASSERT_EQUALS(false,
                      instantiateMatch("ConvertHelper < From, To > c ;\n",
                                       2, ":: %name% ("));
        ASSERT_EQUALS(true,
                      instantiateMatch("ConvertHelper < From, To > :: Create ( ) ;\n",
                                       2, ":: %name% ("));
        ASSERT_EQUALS(false,
                      instantiateMatch("integral_constant < bool, sizeof ( ConvertHelper < From, To > :: Create ( ) ) > ;\n",
                                       2, ":: %name% ("));
        ASSERT_EQUALS(false,
                      instantiateMatch("integral_constant < bool, sizeof ( ns :: ConvertHelper < From, To > :: Create ( ) ) > ;\n",
                                       2, ":: %name% ("));
    }

    void templateParameterWithoutName() {
        ASSERT_EQUALS(1U, templateParameters("template<typename = void> struct s;\n"));
        ASSERT_EQUALS(1U, templateParameters("template<template<typename = float> typename T> struct A {\n"
                                             "    void f();\n"
                                             "    void g();\n"
                                             "};n\n"));
    }

    void templateTypeDeduction1() { // #8962
        const char code[] = "template<typename T>\n"
                            "void f(T n) { (void)n; }\n"
                            "static void func() {\n"
                            "    f(0);\n"
                            "    f(0u);\n"
                            "    f(0U);\n"
                            "    f(0l);\n"
                            "    f(0L);\n"
                            "    f(0ul);\n"
                            "    f(0UL);\n"
                            "    f(0ll);\n"
                            "    f(0LL);\n"
                            "    f(0ull);\n"
                            "    f(0ULL);\n"
                            "    f(0.0);\n"
                            "    f(0.0f);\n"
                            "    f(0.0F);\n"
                            "    f(0.0l);\n"
                            "    f(0.0L);\n"
                            "    f('c');\n"
                            "    f(L'c');\n"
                            "    f(\"string\");\n"
                            "    f(L\"string\");\n"
                            "    f(true);\n"
                            "    f(false);\n"
                            "}\n";
        const char expected[] = "void f<int> ( int n ) ; "
                                "void f<unsignedint> ( unsigned int n ) ; "
                                "void f<long> ( long n ) ; "
                                "void f<unsignedlong> ( unsigned long n ) ; "
                                "void f<longlong> ( long long n ) ; "
                                "void f<unsignedlonglong> ( unsigned long long n ) ; "
                                "void f<double> ( double n ) ; "
                                "void f<float> ( float n ) ; "
                                "void f<longdouble> ( long double n ) ; "
                                "void f<char> ( char n ) ; "
                                "void f<wchar_t> ( wchar_t n ) ; "
                                "void f<constchar*> ( const char * n ) ; "
                                "void f<constwchar_t*> ( const wchar_t * n ) ; "
                                "void f<bool> ( bool n ) ; "
                                "static void func ( ) { "
                                "f<int> ( 0 ) ; "
                                "f<unsignedint> ( 0u ) ; "
                                "f<unsignedint> ( 0U ) ; "
                                "f<long> ( 0l ) ; "
                                "f<long> ( 0L ) ; "
                                "f<unsignedlong> ( 0ul ) ; "
                                "f<unsignedlong> ( 0UL ) ; "
                                "f<longlong> ( 0ll ) ; "
                                "f<longlong> ( 0LL ) ; "
                                "f<unsignedlonglong> ( 0ull ) ; "
                                "f<unsignedlonglong> ( 0ULL ) ; "
                                "f<double> ( 0.0 ) ; "
                                "f<float> ( 0.0f ) ; "
                                "f<float> ( 0.0F ) ; "
                                "f<longdouble> ( 0.0l ) ; "
                                "f<longdouble> ( 0.0L ) ; "
                                "f<char> ( 'c' ) ; "
                                "f<wchar_t> ( L'c' ) ; "
                                "f<constchar*> ( \"string\" ) ; "
                                "f<constwchar_t*> ( L\"string\" ) ; "
                                "f<bool> ( true ) ; "
                                "f<bool> ( false ) ; "
                                "} "
                                "void f<int> ( int n ) { ( void ) n ; } "
                                "void f<unsignedint> ( unsigned int n ) { ( void ) n ; } "
                                "void f<long> ( long n ) { ( void ) n ; } "
                                "void f<unsignedlong> ( unsigned long n ) { ( void ) n ; } "
                                "void f<longlong> ( long long n ) { ( void ) n ; } "
                                "void f<unsignedlonglong> ( unsigned long long n ) { ( void ) n ; } "
                                "void f<double> ( double n ) { ( void ) n ; } "
                                "void f<float> ( float n ) { ( void ) n ; } "
                                "void f<longdouble> ( long double n ) { ( void ) n ; } "
                                "void f<char> ( char n ) { ( void ) n ; } "
                                "void f<wchar_t> ( wchar_t n ) { ( void ) n ; } "
                                "void f<constchar*> ( const char * n ) { ( void ) n ; } "
                                "void f<constwchar_t*> ( const wchar_t * n ) { ( void ) n ; } "
                                "void f<bool> ( bool n ) { ( void ) n ; }";

        ASSERT_EQUALS(expected, tok(code));
        ASSERT_EQUALS("", errout_str());
    }

    void templateTypeDeduction2() {
        const char code[] = "template<typename T, typename U>\n"
                            "void f(T t, U u) { }\n"
                            "static void func() {\n"
                            "    f(0, 0.0);\n"
                            "    f(0.0, 0);\n"
                            "}\n";

        const char expected[] = "void f<int,double> ( int t , double u ) ; "
                                "void f<double,int> ( double t , int u ) ; "
                                "static void func ( ) { "
                                "f<int,double> ( 0 , 0.0 ) ; "
                                "f<double,int> ( 0.0 , 0 ) ; "
                                "} "
                                "void f<int,double> ( int t , double u ) { } "
                                "void f<double,int> ( double t , int u ) { }";

        ASSERT_EQUALS(expected, tok(code));
    }

    void templateTypeDeduction3() {  // #9975
        const char code[] = "struct A {\n"
                            "    int a = 1;\n"
                            "    void f() { g(1); }\n"
                            "    template <typename T> void g(T x) { a = 2; }\n"
                            "};\n"
                            "int main() {\n"
                            "    A a;\n"
                            "    a.f();\n"
                            "}\n";
        const char exp[]  = "struct A { "
                            "int a ; a = 1 ; "
                            "void f ( ) { g<int> ( 1 ) ; } "
                            "void g<int> ( int x ) ; "
                            "} ; "
                            "int main ( ) { "
                            "A a ; "
                            "a . f ( ) ; "
                            "} void A :: g<int> ( int x ) { a = 2 ; }";
        ASSERT_EQUALS(exp, tok(code));
    }

    void templateTypeDeduction4() {  // #9983
        {
            const char code[] = "int a = 1;\n"
                                "template <typename T> void f(T x, T y) { a = x + y; }\n"
                                "void test() { f(0, 0); }\n";
            const char exp[]  = "int a ; a = 1 ; "
                                "void f<int> ( int x , int y ) ; "
                                "void test ( ) { f<int> ( 0 , 0 ) ; } "
                                "void f<int> ( int x , int y ) { a = x + y ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            const char code[] = "int a = 1;\n"
                                "template <typename T> void f(T x, double y) { a = x + y; }\n"
                                "void test() { f(0, 0.0); }\n";
            const char exp[]  = "int a ; a = 1 ; "
                                "void f<int> ( int x , double y ) ; "
                                "void test ( ) { f<int> ( 0 , 0.0 ) ; } "
                                "void f<int> ( int x , double y ) { a = x + y ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            const char code[] = "int a = 1;\n"
                                "template <typename T> void f(double x, T y) { a = x + y; }\n"
                                "void test() { f(0.0, 0); }\n";
            const char exp[]  = "int a ; a = 1 ; "
                                "void f<int> ( double x , int y ) ; "
                                "void test ( ) { f<int> ( 0.0 , 0 ) ; } "
                                "void f<int> ( double x , int y ) { a = x + y ; }";
            ASSERT_EQUALS(exp, tok(code));
        }

        {
            const char code[] = "int a = 1;\n"
                                "template <typename T> void f(double x, T y) { a = x + y; }\n"
                                "template <typename T> void f(int x, T y) { a = x + y; }\n"
                                "void test() {\n"
                                "    f(0, 0);\n"
                                "    f(0.0, 0);\n"
                                "    f(0, 0.0);\n"
                                "    f(0.0, 0.0);\n"
                                "}\n";
            const char exp[]  = "int a ; a = 1 ; "
                                "void f<int> ( int x , int y ) ; "
                                "void f<int> ( double x , int y ) ; "
                                "void f<double> ( int x , double y ) ; "
                                "void f<double> ( double x , double y ) ; "
                                "void test ( ) { "
                                "f<int> ( 0 , 0 ) ; "
                                "f<int> ( 0.0 , 0 ) ; "
                                "f<double> ( 0 , 0.0 ) ; "
                                "f<double> ( 0.0 , 0.0 ) ; "
                                "} "
                                "void f<int> ( int x , int y ) { a = x + y ; } "
                                "void f<int> ( double x , int y ) { a = x + y ; } "
                                "void f<double> ( int x , double y ) { a = x + y ; } "
                                "void f<double> ( double x , double y ) { a = x + y ; }";

            const char act[]  = "int a ; a = 1 ; "
                                "template < typename T > void f ( double x , T y ) { a = x + y ; } "
                                "void f<int> ( int x , int y ) ; void f<double> ( int x , double y ) ; "
                                "void test ( ) { "
                                "f<int> ( 0 , 0 ) ; "
                                "f<int> ( 0.0 , 0 ) ; "
                                "f<double> ( 0 , 0.0 ) ; "
                                "f<double> ( 0.0 , 0.0 ) ; "
                                "} "
                                "void f<int> ( int x , int y ) { a = x + y ; } "
                                "void f<double> ( int x , double y ) { a = x + y ; }";
            TODO_ASSERT_EQUALS(exp, act, tok(code));
        }
        {
            const char code[] = "int a = 1;\n"
                                "template <typename T, typename U> void f(T x, U y) { a = x + y; }\n"
                                "void test() { f(0, 0.0); }\n";
            const char exp[]  = "int a ; a = 1 ; "
                                "void f<int,double> ( int x , double y ) ; "
                                "void test ( ) { f<int,double> ( 0 , 0.0 ) ; } "
                                "void f<int,double> ( int x , double y ) { a = x + y ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
    }

    void templateTypeDeduction5() {
        {
            const char code[] = "class Fred {\n"
                                "public:\n"
                                "    template <class T> Fred(T t) { }\n"
                                "};\n"
                                "Fred fred1 = Fred(0);\n"
                                "Fred fred2 = Fred(0.0);\n"
                                "Fred fred3 = Fred(\"zero\");\n"
                                "Fred fred4 = Fred(false);\n";
            const char exp[]  = "class Fred { "
                                "public: "
                                "Fred<int> ( int t ) ; "
                                "Fred<double> ( double t ) ; "
                                "Fred<constchar*> ( const char * t ) ; "
                                "Fred<bool> ( bool t ) ; "
                                "} ; "
                                "Fred fred1 ; fred1 = Fred<int> ( 0 ) ; "
                                "Fred fred2 ; fred2 = Fred<double> ( 0.0 ) ; "
                                "Fred fred3 ; fred3 = Fred<constchar*> ( \"zero\" ) ; "
                                "Fred fred4 ; fred4 = Fred<bool> ( false ) ; "
                                "Fred :: Fred<int> ( int t ) { } "
                                "Fred :: Fred<double> ( double t ) { } "
                                "Fred :: Fred<constchar*> ( const char * t ) { } "
                                "Fred :: Fred<bool> ( bool t ) { }";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            const char code[] = "namespace NS {\n"
                                "class Fred {\n"
                                "public:\n"
                                "    template <class T> Fred(T t) { }\n"
                                "};\n"
                                "Fred fred1 = Fred(0);\n"
                                "Fred fred2 = Fred(0.0);\n"
                                "Fred fred3 = Fred(\"zero\");\n"
                                "Fred fred4 = Fred(false);\n"
                                "}\n"
                                "NS::Fred fred1 = NS::Fred(0);\n"
                                "NS::Fred fred2 = NS::Fred(0.0);\n"
                                "NS::Fred fred3 = NS::Fred(\"zero\");\n"
                                "NS::Fred fred4 = NS::Fred(false);\n";
            const char exp[]  = "namespace NS { "
                                "class Fred { "
                                "public: "
                                "Fred<int> ( int t ) ; "
                                "Fred<double> ( double t ) ; "
                                "Fred<constchar*> ( const char * t ) ; "
                                "Fred<bool> ( bool t ) ; "
                                "} ; "
                                "Fred fred1 ; fred1 = Fred<int> ( 0 ) ; "
                                "Fred fred2 ; fred2 = Fred<double> ( 0.0 ) ; "
                                "Fred fred3 ; fred3 = Fred<constchar*> ( \"zero\" ) ; "
                                "Fred fred4 ; fred4 = Fred<bool> ( false ) ; "
                                "} "
                                "NS :: Fred fred1 ; fred1 = NS :: Fred<int> ( 0 ) ; "
                                "NS :: Fred fred2 ; fred2 = NS :: Fred<double> ( 0.0 ) ; "
                                "NS :: Fred fred3 ; fred3 = NS :: Fred<constchar*> ( \"zero\" ) ; "
                                "NS :: Fred fred4 ; fred4 = NS :: Fred<bool> ( false ) ; "
                                "NS :: Fred :: Fred<int> ( int t ) { } "
                                "NS :: Fred :: Fred<double> ( double t ) { } "
                                "NS :: Fred :: Fred<constchar*> ( const char * t ) { } "
                                "NS :: Fred :: Fred<bool> ( bool t ) { }";
            ASSERT_EQUALS(exp, tok(code));
        }
    }

    void templateTypeDeduction6()
    { // type deduction from variables
        const char code[] = "template <typename T> void f(T n) { (void)n; }\n"
                            "struct MyClass { int m; };\n"
                            "void func() {\n"
                            "    unsigned long long ull = 0;\n"
                            "    const char* p = \"abc\";\n"
                            "    double d = 1.0;\n"
                            "    int arr[3];\n"
                            "    MyClass mc;\n"
                            "    f(ull);\n"
                            "    f(p);\n"
                            "    f(d);\n"
                            "    f(arr);\n"
                            "    f(mc);\n"
                            "}";
        const char exp[] = "void f<unsignedlonglong> ( unsigned long long n ) ; "
                           "void f<constchar*> ( const char * n ) ; "
                           "void f<double> ( double n ) ; "
                           "void f<int*> ( int * n ) ; "
                           "void f<MyClass> ( MyClass n ) ; "
                           "struct MyClass { int m ; } ; "
                           "void func ( ) { "
                           "unsigned long long ull ; ull = 0 ; "
                           "const char * p ; p = \"abc\" ; "
                           "double d ; d = 1.0 ; "
                           "int arr [ 3 ] ; "
                           "MyClass mc ; "
                           "f<unsignedlonglong> ( ull ) ; "
                           "f<constchar*> ( p ) ; "
                           "f<double> ( d ) ; "
                           "f<int*> ( arr ) ; "
                           "f<MyClass> ( mc ) ; "
                           "} "
                           "void f<unsignedlonglong> ( unsigned long long n ) { ( void ) n ; } "
                           "void f<constchar*> ( const char * n ) { ( void ) n ; } "
                           "void f<double> ( double n ) { ( void ) n ; } "
                           "void f<int*> ( int * n ) { ( void ) n ; } "
                           "void f<MyClass> ( MyClass n ) { ( void ) n ; }";
        ASSERT_EQUALS(exp, tok(code));
        ASSERT_EQUALS("", errout_str());
    }

    void templateTypeDeduction7()
    { // parameter forms: T, T&, const T&, T*
        const char code[] = "template <typename T> void byval(T x) { (void)x; }\n"
                            "template <typename T> void byref(T& x) { (void)x; }\n"
                            "template <typename T> void bycref(const T& x) { (void)x; }\n"
                            "template <typename T> void byptr(T* x) { (void)x; }\n"
                            "void func() {\n"
                            "    const int ci = 1;\n"
                            "    int i = 2;\n"
                            "    int& r = i;\n"
                            "    const char* s = \"x\";\n"
                            "    byval(ci);\n"
                            "    byref(ci);\n"
                            "    bycref(ci);\n"
                            "    byptr(s);\n"
                            "    byval(r);\n"
                            "}";
        const char exp[] = "void byval<int> ( int x ) ; "
                           "void byref<constint> ( const int & x ) ; "
                           "void bycref<int> ( const int & x ) ; "
                           "void byptr<constchar> ( const char * x ) ; "
                           "void func ( ) { "
                           "const int ci = 1 ; "
                           "int i ; i = 2 ; "
                           "int & r = i ; "
                           "const char * s ; s = \"x\" ; "
                           "byval<int> ( ci ) ; "
                           "byref<constint> ( ci ) ; "
                           "bycref<int> ( ci ) ; "
                           "byptr<constchar> ( s ) ; "
                           "byval<int> ( r ) ; "
                           "} "
                           "void byptr<constchar> ( const char * x ) { ( void ) x ; } "
                           "void bycref<int> ( const int & x ) { ( void ) x ; } "
                           "void byref<constint> ( const int & x ) { ( void ) x ; } "
                           "void byval<int> ( int x ) { ( void ) x ; }";
        ASSERT_EQUALS(exp, tok(code));
        ASSERT_EQUALS("", errout_str());
    }

    void templateTypeDeduction8()
    { // type deduction from expressions
        const char code[] = "template <typename T> void f(T n) { (void)n; }\n"
                            "int geti();\n"
                            "void func() {\n"
                            "    short s = 2;\n"
                            "    double d = 1.0;\n"
                            "    const char* p = \"abc\";\n"
                            "    f(s + 1);\n"
                            "    f(&d);\n"
                            "    f(*p);\n"
                            "    f((unsigned char)s);\n"
                            "    f(static_cast<float>(d));\n"
                            "    f(geti());\n"
                            "    f(s == 1);\n"
                            "}";
        const char exp[] = "void f<int> ( int n ) ; "
                           "void f<double*> ( double * n ) ; "
                           "void f<char> ( char n ) ; "
                           "void f<unsignedchar> ( unsigned char n ) ; "
                           "void f<float> ( float n ) ; "
                           "void f<bool> ( bool n ) ; "
                           "int geti ( ) ; "
                           "void func ( ) { "
                           "short s ; s = 2 ; "
                           "double d ; d = 1.0 ; "
                           "const char * p ; p = \"abc\" ; "
                           "f<int> ( s + 1 ) ; "
                           "f<double*> ( & d ) ; "
                           "f<char> ( * p ) ; "
                           "f<unsignedchar> ( ( unsigned char ) s ) ; "
                           "f<float> ( static_cast < float > ( d ) ) ; "
                           "f<int> ( geti ( ) ) ; "
                           "f<bool> ( s == 1 ) ; "
                           "} "
                           "void f<int> ( int n ) { ( void ) n ; } "
                           "void f<double*> ( double * n ) { ( void ) n ; } "
                           "void f<char> ( char n ) { ( void ) n ; } "
                           "void f<unsignedchar> ( unsigned char n ) { ( void ) n ; } "
                           "void f<float> ( float n ) { ( void ) n ; } "
                           "void f<bool> ( bool n ) { ( void ) n ; }";
        ASSERT_EQUALS(exp, tok(code));
        ASSERT_EQUALS("", errout_str());
    }

    void templateTypeDeduction9()
    { // multiple parameters, scopes, bailouts
        {
            // multiple template parameters, deduction from variables
            const char code[] = "template <typename T, typename U> void f(T t, U u) { }\n"
                                "void func() {\n"
                                "    int i = 1;\n"
                                "    double d = 2.0;\n"
                                "    f(i, d);\n"
                                "}";
            const char exp[] = "void f<int,double> ( int t , double u ) ; "
                               "void func ( ) { "
                               "int i ; i = 1 ; "
                               "double d ; d = 2.0 ; "
                               "f<int,double> ( i , d ) ; "
                               "} "
                               "void f<int,double> ( int t , double u ) { }";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            // inconsistent deduction => don't deduce
            const char code[] = "template <typename T> void f(T a, T b) { }\n"
                                "void func() {\n"
                                "    int i = 1;\n"
                                "    long l0 = 2;\n"
                                "    f(i, l0);\n"
                                "}";
            const char exp[] = "template < typename T > void f ( T a , T b ) { } "
                               "void func ( ) { "
                               "int i ; i = 1 ; "
                               "long l0 ; l0 = 2 ; "
                               "f ( i , l0 ) ; "
                               "}";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            // unknown variable => don't deduce
            const char code[] = "template <typename T> void f(T n) { }\n"
                                "void func() {\n"
                                "    f(unknown);\n"
                                "}";
            const char exp[] = "template < typename T > void f ( T n ) { } "
                               "void func ( ) { "
                               "f ( unknown ) ; "
                               "}";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            // the innermost declaration shadows outer scopes
            const char code[] = "template <typename T> void f(T n) { }\n"
                                "int x;\n"
                                "void func1() {\n"
                                "    double x = 1.0;\n"
                                "    f(x);\n"
                                "}\n"
                                "void func2(float x) {\n"
                                "    f(x);\n"
                                "}\n"
                                "void func3() {\n"
                                "    f(x);\n"
                                "}";
            const char exp[] = "void f<double> ( double n ) ; "
                               "void f<float> ( float n ) ; "
                               "void f<int> ( int n ) ; "
                               "int x ; "
                               "void func1 ( ) { "
                               "double x ; x = 1.0 ; "
                               "f<double> ( x ) ; "
                               "} "
                               "void func2 ( float x ) { "
                               "f<float> ( x ) ; "
                               "} "
                               "void func3 ( ) { "
                               "f<int> ( x ) ; "
                               "} "
                               "void f<double> ( double n ) { } "
                               "void f<float> ( float n ) { } "
                               "void f<int> ( int n ) { }";
            ASSERT_EQUALS(exp, tok(code));
        }
    }

    void templateTypeDeduction10()
    { // parameters are visible in constructor
      // initializer lists and const methods
        const char code[] = "struct A {\n"
                            "    template<class T> void tf(T t) { (void)t; }\n"
                            "    int m;\n"
                            "    A(long n) : m(0) { tf(n); }\n"
                            "    void g(float v) const { tf(v); }\n"
                            "};";
        const char exp[] = "struct A { "
                           "void tf<long> ( long t ) ; "
                           "void tf<float> ( float t ) ; "
                           "int m ; "
                           "A ( long n ) : m ( 0 ) { tf<long> ( n ) ; } "
                           "void g ( float v ) const { tf<float> ( v ) ; } "
                           "} ; "
                           "void A :: tf<long> ( long t ) { ( void ) t ; } "
                           "void A :: tf<float> ( float t ) { ( void ) t ; }";
        ASSERT_EQUALS(exp, tok(code));
        ASSERT_EQUALS("", errout_str());
    }

    void templateTypeDeduction11()
    { // unqualified lookup: enclosing scopes, shadowing
        {
            // global function template called from a class scope
            const char code[] = "template<typename T> void f(T n) { (void)n; }\n"
                                "struct A {\n"
                                "    int m;\n"
                                "    A(long n) : m(0) { f(n); }\n"
                                "    void g(float v) const { f(v); }\n"
                                "};";
            const char exp[] = "void f<long> ( long n ) ; "
                               "void f<float> ( float n ) ; "
                               "struct A { "
                               "int m ; "
                               "A ( long n ) : m ( 0 ) { f<long> ( n ) ; } "
                               "void g ( float v ) const { f<float> ( v ) ; } "
                               "} ; "
                               "void f<long> ( long n ) { ( void ) n ; } "
                               "void f<float> ( float n ) { ( void ) n ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            // global function template called from a class nested in a namespace
            const char code[] = "template<typename T> T twice(T v) { return v + v; }\n"
                                "namespace N {\n"
                                "    struct Inner {\n"
                                "        long go(int a) { return twice(a); }\n"
                                "    };\n"
                                "}";
            const char exp[] = "int twice<int> ( int v ) ; "
                               "namespace N { "
                               "struct Inner { "
                               "long go ( int a ) { return twice<int> ( a ) ; } "
                               "} ; "
                               "} "
                               "int twice<int> ( int v ) { return v + v ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            // a member function template shadows a global function template
            const char code[] = "template<typename T> void dup(T t) { (void)t; }\n"
                                "struct B {\n"
                                "    template<typename T> void dup(T t) { (void)t; }\n"
                                "    void m() { dup(1L); }\n"
                                "};";
            const char exp[] = "template < typename T > void dup ( T t ) { ( void ) t ; } "
                               "struct B { "
                               "void dup<long> ( long t ) ; "
                               "void m ( ) { dup<long> ( 1L ) ; } "
                               "} ; "
                               "void B :: dup<long> ( long t ) { ( void ) t ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
    }

    void templateTypeDeduction12()
    { // base class member templates, out of class method bodies
        {
            // class members are visible in out of class member function bodies
            const char code[] = "struct A {\n"
                                "    int m;\n"
                                "    template<class T> void tf(T t) { (void)t; }\n"
                                "    void g();\n"
                                "    long getl();\n"
                                "};\n"
                                "void A::g() {\n"
                                "    tf(m);\n"
                                "    tf(getl());\n"
                                "}";
            const char exp[] = "struct A { "
                               "int m ; "
                               "void tf<int> ( int t ) ; "
                               "void tf<long> ( long t ) ; "
                               "void g ( ) ; "
                               "long getl ( ) ; "
                               "} ; "
                               "void A :: g ( ) { "
                               "tf<int> ( m ) ; "
                               "tf<long> ( getl ( ) ) ; "
                               "} "
                               "void A :: tf<int> ( int t ) { ( void ) t ; } "
                               "void A :: tf<long> ( long t ) { ( void ) t ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            // a member template of a base class is called with an inherited
            // member variable as the argument
            const char code[] = "struct Base {\n"
                                "    template<class T> void btf(T t) { (void)t; }\n"
                                "    int bm;\n"
                                "};\n"
                                "struct Derived : public Base {\n"
                                "    void use() { btf(bm); }\n"
                                "};";
            const char exp[] = "struct Base { "
                               "void btf<int> ( int t ) ; "
                               "int bm ; "
                               "} ; "
                               "struct Derived : public Base { "
                               "void use ( ) { Base :: btf<int> ( bm ) ; } "
                               "} ; "
                               "void Base :: btf<int> ( int t ) { ( void ) t ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            // the base class is a class template instantiation: its name is one token
            const char code[] = "template<class T> struct A {\n"
                                "    template<class U> void put(U* p) const { *p = 1; }\n"
                                "};\n"
                                "struct B : A<int> {\n"
                                "    void h() const { long* p = nullptr; put(p); }\n"
                                "};";
            const char exp[] = "struct A<int> ; "
                               "struct B : A<int> { "
                               "void h ( ) const { long * p ; p = nullptr ; A<int> :: put<long> ( p ) ; } "
                               "} ; "
                               "struct A<int> { "
                               "void put<long> ( long * p ) const ; "
                               "} ; "
                               "void A<int> :: put<long> ( long * p ) const { * p = 1 ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            // a deduced type that is nested in a class template instantiation
            const char code[] = "template<class T> struct A { struct In { int v; }; };\n"
                                "template<class U> U* id(U* u) { return u; }\n"
                                "void g(A<int>::In* x) { id(x); }";
            const char exp[] = "struct A<int> ; "
                               "A<int> :: In * id<A<int>::In> ( A<int> :: In * u ) ; "
                               "void g ( A<int> :: In * x ) { id<A<int>::In> ( x ) ; } "
                               "struct A<int> { struct In { int v ; } ; } ; "
                               "A<int> :: In * id<A<int>::In> ( A<int> :: In * u ) { return u ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            // transitive base classes across namespaces, in inline and in
            // out of class member function bodies; a derived class member
            // template shadows the base class one
            const char code[] = "namespace N {\n"
                                "    struct GrandBase {\n"
                                "        template<class T> void gtf(T t) { (void)t; }\n"
                                "        double gm;\n"
                                "    };\n"
                                "    struct Mid : public GrandBase {};\n"
                                "}\n"
                                "struct Leaf : N::Mid {\n"
                                "    void inlineUse() { gtf(gm); }\n"
                                "    void outOfClassUse();\n"
                                "};\n"
                                "void Leaf::outOfClassUse() { gtf(gm); }\n"
                                "struct Shadowing : N::GrandBase {\n"
                                "    template<class T> void gtf(T t) { (void)t; }\n"
                                "    void s() { gtf(1); }\n"
                                "};";
            const char exp[] = "namespace N { "
                               "struct GrandBase { "
                               "void gtf<double> ( double t ) ; "
                               "double gm ; "
                               "} ; "
                               "struct Mid : public GrandBase { } ; "
                               "} "
                               "struct Leaf : N :: Mid { "
                               "void inlineUse ( ) { N :: GrandBase :: gtf<double> ( gm ) ; } "
                               "void outOfClassUse ( ) ; "
                               "} ; "
                               "void Leaf :: outOfClassUse ( ) { N :: GrandBase :: gtf<double> ( gm ) ; } "
                               "struct Shadowing : N :: GrandBase { "
                               "void gtf<int> ( int t ) ; "
                               "void s ( ) { gtf<int> ( 1 ) ; } "
                               "} ; "
                               "void Shadowing :: gtf<int> ( int t ) { ( void ) t ; } "
                               "void N :: GrandBase :: gtf<double> ( double t ) { ( void ) t ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
    }

    void templateTypeDeduction13()
    { // members declared after the member function are visible
        {
            const char code[] = "struct A {\n"
                                "    template<class T> void tf(T t) { (void)t; }\n"
                                "    void m() { tf(later); tf(getl()); }\n"
                                "    int later;\n"
                                "    long getl();\n"
                                "};";
            const char exp[] = "struct A { "
                               "void tf<int> ( int t ) ; "
                               "void tf<long> ( long t ) ; "
                               "void m ( ) { tf<int> ( later ) ; tf<long> ( getl ( ) ) ; } "
                               "int later ; "
                               "long getl ( ) ; "
                               "} ; "
                               "void A :: tf<int> ( int t ) { ( void ) t ; } "
                               "void A :: tf<long> ( long t ) { ( void ) t ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            // constructor body; the member template is also declared later
            const char code[] = "struct B {\n"
                                "    B() : v(1.0f) { tf(later); }\n"
                                "    template<class T> void tf(T t) { (void)t; }\n"
                                "    float v;\n"
                                "    double later;\n"
                                "};";
            const char exp[] = "struct B { "
                               "B ( ) : v ( 1.0f ) { tf<double> ( later ) ; } "
                               "void tf<double> ( double t ) ; "
                               "float v ; "
                               "double later ; "
                               "} ; "
                               "void B :: tf<double> ( double t ) { ( void ) t ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            // a parameter shadows a member that is declared later
            const char code[] = "struct C {\n"
                                "    template<class T> void tf(T t) { (void)t; }\n"
                                "    void n(short x) { tf(x); }\n"
                                "    void o() { tf(x); }\n"
                                "    long x;\n"
                                "};";
            const char exp[] = "struct C { "
                               "void tf<short> ( short t ) ; "
                               "void tf<long> ( long t ) ; "
                               "void n ( short x ) { tf<short> ( x ) ; } "
                               "void o ( ) { tf<long> ( x ) ; } "
                               "long x ; "
                               "} ; "
                               "void C :: tf<short> ( short t ) { ( void ) t ; } "
                               "void C :: tf<long> ( long t ) { ( void ) t ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
    }

    void templateTypeDeduction14()
    { // a non template overload might be a better match: don't deduce
        {
            // the non template h(char) wins the overload resolution
            const char code[] = "template<class T> T h(T t) { return t; }\n"
                                "long h(char);\n"
                                "void use1() {\n"
                                "    char c = 'x';\n"
                                "    h(c);\n"
                                "}";
            const char exp[] = "template < class T > T h ( T t ) { return t ; } "
                               "long h ( char ) ; "
                               "void use1 ( ) { "
                               "char c ; c = 'x' ; "
                               "h ( c ) ; "
                               "}";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            // member function overload set
            const char code[] = "struct M {\n"
                                "    template<class T> void mf(T t) { (void)t; }\n"
                                "    void mf(int);\n"
                                "    void go(long l) { mf(l); }\n"
                                "};";
            const char exp[] = "struct M { "
                               "template < class T > void mf ( T t ) { ( void ) t ; } "
                               "void mf ( int ) ; "
                               "void go ( long l ) { mf ( l ) ; } "
                               "} ;";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            // non template overload in a base class
            const char code[] = "struct Base {\n"
                                "    template<class T> void bf(T t) { (void)t; }\n"
                                "    void bf(int);\n"
                                "};\n"
                                "struct Derived : public Base {\n"
                                "    void use(long l) { bf(l); }\n"
                                "};";
            const char exp[] = "struct Base { "
                               "template < class T > void bf ( T t ) { ( void ) t ; } "
                               "void bf ( int ) ; "
                               "} ; "
                               "struct Derived : public Base { "
                               "void use ( long l ) { bf ( l ) ; } "
                               "} ;";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            // overloaded function templates => don't deduce
            const char code[] = "template<class T> void g(T t) { (void)t; }\n"
                                "template<class T> void g(T* t) { (void)t; }\n"
                                "void use(long l) { g(l); }";
            const char exp[] = "template < class T > void g ( T t ) { ( void ) t ; } "
                               "template < class T > void g ( T * t ) { ( void ) t ; } "
                               "void use ( long l ) { g ( l ) ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            // overloads that differ only in the sign or length of a concrete parameter:
            // the type is one token with flags, the string alone does not tell them apart
            const char code[] = "template<class T> T f(T a, int b) { return a + b; }\n"
                                "template<class T> T f(T a, unsigned int b) { return a / b; }\n"
                                "template<class T> T g(T a, long b) { return a + b; }\n"
                                "template<class T> T g(T a, long long b) { return a / b; }\n"
                                "template<class T> T h(T a, char b) { return a + b; }\n"
                                "template<class T> T h(T a, signed char b) { return a / b; }\n"
                                "int use(int x, int y) { return f(x, y) + g(x, y) + h(x, y); }";
            const char exp[] = "template < class T > T f ( T a , int b ) { return a + b ; } "
                               "template < class T > T f ( T a , unsigned int b ) { return a / b ; } "
                               "template < class T > T g ( T a , long b ) { return a + b ; } "
                               "template < class T > T g ( T a , long long b ) { return a / b ; } "
                               "template < class T > T h ( T a , char b ) { return a + b ; } "
                               "template < class T > T h ( T a , signed char b ) { return a / b ; } "
                               "int use ( int x , int y ) { return f ( x , y ) + g ( x , y ) + h ( x , y ) ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            // the same parameter type spelled differently is still one overload
            const char code[] = "template<class T> T f(T a, unsigned b);\n"
                                "template<class T> T f(T a, unsigned int b) { return a + b; }\n"
                                "int use(int x, unsigned y) { return f(x, y); }";
            const char exp[] = "int f<int> ( int a , unsigned int b ) ; "
                               "int use ( int x , unsigned int y ) { return f<int> ( x , y ) ; } "
                               "int f<int> ( int a , unsigned int b ) { return a + b ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            // substitution of the template would fail (SFINAE) and the non template
            // overload wins the overload resolution => don't deduce
            const char code[] = "template<class T>\n"
                                "typename T::type f(T x) { return x; }\n"
                                "int f(int x) { return x; }\n"
                                "int use(int y) { return f(y); }";
            const char exp[] = "template < class T > "
                               "T :: type f ( T x ) { return x ; } "
                               "int f ( int x ) { return x ; } "
                               "int use ( int y ) { return f ( y ) ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            // same overload set with a literal argument: the literal deduction runs
            // before any type information exists and has no overload guards, so it
            // wrongly instantiates the template instead of keeping the call to the
            // non template overload
            const char code[] = "template<class T>\n"
                                "typename T::type f(T x) { return x; }\n"
                                "int f(int x) { return x; }\n"
                                "int use() { return f(1); }";
            const char exp[] = "template < class T > "
                               "T :: type f ( T x ) { return x ; } "
                               "int f ( int x ) { return x ; } "
                               "int use ( ) { return f ( 1 ) ; }";
            const char act[] = "int :: type f<int> ( int x ) ; "
                               "int f ( int x ) { return x ; } "
                               "int use ( ) { return f<int> ( 1 ) ; } "
                               "int :: type f<int> ( int x ) { return x ; }";
            TODO_ASSERT_EQUALS(exp, act, tok(code));
        }
        {
            // a function declared in a block scope hides the template: name lookup stops there
            const char code[] = "template<class T> int f(T x) { return 100 / x; }\n"
                                "int g() { int f(long); int i = 0; return f(i); }";
            const char exp[] = "template < class T > int f ( T x ) { return 100 / x ; } "
                               "int g ( ) { int f ( long ) ; int i ; i = 0 ; return f ( i ) ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            // "extern" declaration in an enclosing block, the call in a nested block
            const char code[] = "template<class T> int f(T x) { return 100 / x; }\n"
                                "int g(bool b) { extern int f(long); int i = 0; if (b) { return f(i); } return 0; }";
            const char exp[] = "template < class T > int f ( T x ) { return 100 / x ; } "
                               "int g ( bool b ) { extern int f ( long ) ; int i ; i = 0 ; if ( b ) { return f ( i ) ; } return 0 ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            // a declaration in a sibling block does not hide the template
            const char code[] = "template<class T> int f(T x) { return x; }\n"
                                "int g() { { int f(long); } int i = 0; return f(i); }";
            const char exp[] = "int f<int> ( int x ) ; "
                               "int g ( ) { { int f ( long ) ; } int i ; i = 0 ; return f<int> ( i ) ; } "
                               "int f<int> ( int x ) { return x ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            // exception specifications and trailing return types
            const char code1[] = "template<class T> int f(T x) { return 100 / x; }\n"
                                 "int g() { int f(long) noexcept; int i = 0; return f(i); }";
            const char exp1[] = "template < class T > int f ( T x ) { return 100 / x ; } "
                                "int g ( ) { int f ( long ) noexcept ( true ) ; int i ; i = 0 ; return f ( i ) ; }";
            ASSERT_EQUALS(exp1, tok(code1));

            const char code2[] = "template<class T> int f(T x) { return 100 / x; }\n"
                                 "int g() { int f(long) throw(); int i = 0; return f(i); }";
            const char exp2[] = "template < class T > int f ( T x ) { return 100 / x ; } "
                                "int g ( ) { int f ( long ) throw ( ) ; int i ; i = 0 ; return f ( i ) ; }";
            ASSERT_EQUALS(exp2, tok(code2));

            const char code3[] = "template<class T> int f(T x) { return 100 / x; }\n"
                                 "int g() { auto f(long) -> int; int i = 0; return f(i); }";
            const char exp3[] = "template < class T > int f ( T x ) { return 100 / x ; } "
                                "int g ( ) { auto f ( long ) . int ; int i ; i = 0 ; return f ( i ) ; }";
            ASSERT_EQUALS(exp3, tok(code3));

            const char code4[] = "template<class T> int f(T x) { return 100 / x; }\n"
                                 "int g() { const std::vector<int>* f(long); int i = 0; return f(i) != nullptr; }";
            const char exp4[] = "template < class T > int f ( T x ) { return 100 / x ; } "
                                "int g ( ) { const std :: vector < int > * f ( long ) ; int i ; i = 0 ; return f ( i ) != nullptr ; }";
            ASSERT_EQUALS(exp4, tok(code4));
        }
        {
            // calls in expressions are not declarations
            const char code1[] = "template<class T> int f(T x) { return x; }\n"
                                 "int g() { int i = 0; int y = 2 * f(i); return y; }";
            const char exp1[] = "int f<int> ( int x ) ; "
                                "int g ( ) { int i ; i = 0 ; int y ; y = 2 * f<int> ( i ) ; return y ; } "
                                "int f<int> ( int x ) { return x ; }";
            ASSERT_EQUALS(exp1, tok(code1));

            const char code2[] = "template<class T> int* f(T x) { return &x; }\n"
                                 "int g() { int i = 0; return *f(i); }";
            const char exp2[] = "int * f<int> ( int x ) ; "
                                "int g ( ) { int i ; i = 0 ; return * f<int> ( i ) ; } "
                                "int * f<int> ( int x ) { return & x ; }";
            ASSERT_EQUALS(exp2, tok(code2));

            const char code3[] = "template<class T> int f(T x) { return x; }\n"
                                 "int g(int y) { int i = 0; y * f(i); return y; }";
            const char exp3[] = "int f<int> ( int x ) ; "
                                "int g ( int y ) { int i ; i = 0 ; y * f<int> ( i ) ; return y ; } "
                                "int f<int> ( int x ) { return x ; }";
            ASSERT_EQUALS(exp3, tok(code3));
        }
    }

    void templateTypeDeduction15()
    { // deduction is not affected by "final" on the class
        {
            // members are visible in the out of class member function bodies
            const char code[] = "struct A final {\n"
                                "    template<class T> void tf(T t) { (void)t; }\n"
                                "    int m;\n"
                                "    void g();\n"
                                "};\n"
                                "void A::g() { tf(m); }";
            const char exp[] = "struct A { "
                               "void tf<int> ( int t ) ; "
                               "int m ; "
                               "void g ( ) ; "
                               "} ; "
                               "void A :: g ( ) { tf<int> ( m ) ; } "
                               "void A :: tf<int> ( int t ) { ( void ) t ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            // the base classes of a final class are searched
            const char code[] = "struct Base {\n"
                                "    template<class T> void btf(T t) { (void)t; }\n"
                                "    long bm;\n"
                                "};\n"
                                "struct D final : public Base {\n"
                                "    void use();\n"
                                "};\n"
                                "void D::use() { btf(bm); }";
            const char exp[] = "struct Base { "
                               "void btf<long> ( long t ) ; "
                               "long bm ; "
                               "} ; "
                               "struct D : public Base { "
                               "void use ( ) ; "
                               "} ; "
                               "void D :: use ( ) { Base :: btf<long> ( bm ) ; } "
                               "void Base :: btf<long> ( long t ) { ( void ) t ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
        {
            // inline member function body of a final class
            const char code[] = "struct E final {\n"
                                "    template<class T> void etf(T t) { (void)t; }\n"
                                "    void m() { etf(later); }\n"
                                "    double later;\n"
                                "};";
            const char exp[] = "struct E { "
                               "void etf<double> ( double t ) ; "
                               "void m ( ) { etf<double> ( later ) ; } "
                               "double later ; "
                               "} ; "
                               "void E :: etf<double> ( double t ) { ( void ) t ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
    }

    void templateTypeDeduction16()
    { // the declaration that replaces a template between two blocks of the same namespace
      // must be added to the enclosing scope - a namespace consists of multiple blocks and
      // bodyStart/bodyEnd only track the latest one
        const char code[] = "namespace N { struct A {}; }\n"
                            "template<class T> T* def(T* p, T* d) { return p ? p : d; }\n"
                            "namespace N { struct B {}; }\n"
                            "const char* f(const char* p) { return def(p, \"\"); }";
        const char exp[] = "namespace N { struct A { } ; } "
                           "const char * def<constchar> ( const char * p , const char * d ) ; "
                           "namespace N { struct B { } ; } "
                           "const char * f ( const char * p ) { return def<constchar> ( p , \"\" ) ; } "
                           "const char * def<constchar> ( const char * p , const char * d ) { return p ? p : d ; }";
        ASSERT_EQUALS(exp, tok(code));
    }

    void templateTypeDeductionTokenTypes()
    { // standard types and keywords must keep their token type when the deduce loop
      // rebuilds the symbol database (the teardown clears the symbol associations of
      // all tokens) - a MATCHCOMPILER=Verify build reports the resulting difference
      // between the compiled and the parsed Token::Match
        const char code[] = "template<class T> T id(T x) { return x; }\n"
                            "void* g(void* p) { return id(p); }\n"
                            "int h() { auto y = id(1); return y; }";
        for (const Settings* s : {&settings1, &settings1_fr}) {
            SimpleTokenizer tokenizer(*s, *this);
            ASSERT(tokenizer.tokenize(code));
            int voidCount = 0;
            int autoCount = 0;
            for (const Token* tok2 = tokenizer.tokens(); tok2; tok2 = tok2->next()) {
                if (tok2->str() == "void") {
                    ++voidCount;
                    ASSERT_EQUALS_ENUM(Token::Type::eType, tok2->tokType());
                    ASSERT_EQUALS(true, tok2->isStandardType());
                } else if (tok2->str() == "auto") {
                    ++autoCount;
                    ASSERT(tok2->tokType() == Token::Type::eKeyword || tok2->tokType() == Token::Type::eType);
                }
            }
            ASSERT(voidCount >= 2); // the declaration and the instantiation
            ASSERT_EQUALS(1, autoCount);
        }
    }

    void templateTypeDeductionVarIds()
    { // three instantiations are expanded in one deduction round. The incremental
      // setVarId() keeps the variable ids of the existing tokens and the new tokens get
      // new ids above them: every declaration in the instantiations gets its own id and
      // the uses in each body bind to the declaration of that body
        const char code[] = "template<class T> T f(T x) { T y = x; return y; }\n"
                            "struct S {};\n"
                            "void g(S s, int i, double d) { f(s); f(i); f(d); }";
        const char exp[] =
            "S f<S> ( S x@6 ) ; int f<int> ( int x@7 ) ; double f<double> ( double x@8 ) ; "
            "struct S { } ; "
            "void g ( S s@3 , int i@4 , double d@5 ) { f<S> ( s@3 ) ; f<int> ( i@4 ) ; f<double> ( d@5 ) ; } "
            "S f<S> ( S x@9 ) { S y@10 ; y@10 = x@9 ; return y@10 ; } "
            "int f<int> ( int x@11 ) { int y@12 ; y@12 = x@11 ; return y@12 ; } "
            "double f<double> ( double x@13 ) { double y@14 ; y@14 = x@13 ; return y@14 ; }";
        ASSERT_EQUALS(exp, tokVarId(code));
        // the full rebuild assigns all ids again in token order - the ids differ but the
        // structure is the same
        const char expFullRebuild[] =
            "S f<S> ( S x@1 ) ; int f<int> ( int x@2 ) ; double f<double> ( double x@3 ) ; "
            "struct S { } ; "
            "void g ( S s@4 , int i@5 , double d@6 ) { f<S> ( s@4 ) ; f<int> ( i@5 ) ; f<double> ( d@6 ) ; } "
            "S f<S> ( S x@7 ) { S y@8 ; y@8 = x@7 ; return y@8 ; } "
            "int f<int> ( int x@9 ) { int y@10 ; y@10 = x@9 ; return y@10 ; } "
            "double f<double> ( double x@11 ) { double y@12 ; y@12 = x@11 ; return y@12 ; }";
        ASSERT_EQUALS(expFullRebuild, tokVarId(code, dinit(CheckOptions, $.templateFullRebuild = true)));
    }

    void templateTypeDeductionAccess()
    { // the instantiation of a member template is inserted into the class body next to
      // the template: it must get the access specifier that is in force there, not the
      // default access of the class
        // a public member template of a class that is instantiated from a derived class
        // (the instantiation was reported as an unused private function)
        const char code1[] = "class A {\n"
                             "public:\n"
                             "    template<class T> void f(T x) { (void)x; }\n"
                             "};\n"
                             "struct B : A {\n"
                             "    void g(int i) { f(i); }\n"
                             "};";
        // the last specifier before the template counts - not the specifiers in the
        // nested class or the default access
        const char code2[] = "struct A {\n"
                             "public:\n"
                             "    void h(int i) { f(i); }\n"
                             "protected:\n"
                             "    class Inner { public: int m; };\n"
                             "    template<class T> void f(T x) { (void)x; }\n"
                             "};";
        // a private section of a struct
        const char code3[] = "struct A {\n"
                             "private:\n"
                             "    template<class T> void f(T x) { (void)x; }\n"
                             "public:\n"
                             "    void h(int i) { f(i); }\n"
                             "};";
        for (const Settings* s : {&settings1, &settings1_fr}) {
            {
                SimpleTokenizer tokenizer(*s, *this);
                ASSERT(tokenizer.tokenize(code1));
                const Function* f = findFunctionInScope(tokenizer, "A", "f < int >");
                ASSERT(f != nullptr);
                ASSERT_EQUALS_ENUM(AccessControl::Public, f->access);
            }
            {
                SimpleTokenizer tokenizer(*s, *this);
                ASSERT(tokenizer.tokenize(code2));
                const Function* f = findFunctionInScope(tokenizer, "A", "f < int >");
                ASSERT(f != nullptr);
                ASSERT_EQUALS_ENUM(AccessControl::Protected, f->access);
            }
            {
                SimpleTokenizer tokenizer(*s, *this);
                ASSERT(tokenizer.tokenize(code3));
                const Function* f = findFunctionInScope(tokenizer, "A", "f < int >");
                ASSERT(f != nullptr);
                ASSERT_EQUALS_ENUM(AccessControl::Private, f->access);
            }
        }
    }

    void templateTypeDeductionRedeclared()
    { // a function template that is declared twice before its definition: the symbol
      // database merges the definition into the first declaration but the template
      // simplifier only knows the second declaration, so it removes the second
      // declaration and the definition. The first declaration remains and its function
      // must not keep argument variables that were created from the removed definition
      // (they referred to freed tokens and a freed scope - use after free in ValueFlow)
        const char code[] = "template<class T> void f(T);\n"
                            "template<class T> void f(T);\n"
                            "template<class T> void f(T x) { (void)x; }\n"
                            "void g(int i) { f(i); }";
        for (const Settings* s : {&settings1, &settings1_fr}) {
            SimpleTokenizer tokenizer(*s, *this);
            ASSERT(tokenizer.tokenize(code));
            const SymbolDatabase* symbolDatabase = tokenizer.getSymbolDatabase();

            // every variable in the symbol table belongs to a scope of the database
            std::set<const Scope*> scopes;
            std::transform(symbolDatabase->scopeList.cbegin(), symbolDatabase->scopeList.cend(), std::inserter(scopes, scopes.end()), [](const Scope& scope) {
                return &scope;
            });
            for (const Variable* var : symbolDatabase->variableList()) {
                if (var && var->scope())
                    ASSERT(scopes.count(var->scope()) != 0);
            }

            // the surviving declaration has no body and its argument is declared by a
            // token that is still in the token list
            const Function* decl = findFunctionInScope(tokenizer, "", "f");
            ASSERT(decl != nullptr);
            ASSERT_EQUALS(false, decl->hasBody());
            ASSERT(decl->token == nullptr);
            ASSERT(decl->functionScope == nullptr);
            ASSERT_EQUALS(1U, decl->argumentList.size());
            ASSERT(isLiveToken(tokenizer, decl->argumentList.front().typeStartToken()));
            ASSERT(isLiveToken(tokenizer, decl->argumentList.front().typeEndToken()));

            // the instantiation has a body and an argument
            const Function* inst = findFunctionInScope(tokenizer, "", "f < int >");
            ASSERT(inst != nullptr);
            ASSERT_EQUALS(true, inst->hasBody());
            ASSERT_EQUALS(1U, inst->argumentList.size());
            ASSERT(isLiveToken(tokenizer, inst->argumentList.front().nameToken()));
        }
    }

    void templateTypeDeductionFullRebuild()
    { // --template-full-rebuild recreates the symbol database etc. after each type
      // deduction round instead of updating them incrementally - the result must be
      // the same
        {
            // deduction from variables and expressions
            const char code[] = "template <typename T> void f(T n) { (void)n; }\n"
                                "struct MyClass { int m; };\n"
                                "void func(MyClass mc, unsigned long long ull, double d) {\n"
                                "    f(mc);\n"
                                "    f(ull);\n"
                                "    f(d + 1.5);\n"
                                "}";
            const std::string expected = tok(code);
            ASSERT(expected.find("f<MyClass>") != std::string::npos);
            ASSERT_EQUALS(expected, tok(code, dinit(CheckOptions, $.templateFullRebuild = true)));
        }
        {
            // base class member template: the instantiated declaration is removed in a
            // finalize step
            const char code[] = "struct Base {\n"
                                "    template<class T> void btf(T t) { (void)t; }\n"
                                "    int bm;\n"
                                "};\n"
                                "struct Derived : public Base {\n"
                                "    void use() { btf(bm); }\n"
                                "};";
            const std::string expected = tok(code);
            ASSERT(expected.find("Base :: btf<int>") != std::string::npos);
            ASSERT_EQUALS(expected, tok(code, dinit(CheckOptions, $.templateFullRebuild = true)));
        }
        {
            // nested calls need multiple deduction rounds
            const char code[] = "template<class T> T pass(T x) { return x; }\n"
                                "template<class T> void sink(T x) { (void)x; }\n"
                                "void use(long v) { sink(pass(v)); }";
            const std::string expected = tok(code);
            ASSERT(expected.find("sink<long>") != std::string::npos);
            ASSERT_EQUALS(expected, tok(code, dinit(CheckOptions, $.templateFullRebuild = true)));
        }
        {
            // a member template instantiated from a derived class - the instantiation is
            // inserted into the class body
            const char code[] = "class A {\n"
                                "public:\n"
                                "    template<class T> void f(T x) { (void)x; }\n"
                                "};\n"
                                "struct B : A {\n"
                                "    void g(int i) { f(i); }\n"
                                "};";
            const std::string expected = tok(code);
            ASSERT(expected.find("A :: f<int>") != std::string::npos);
            ASSERT_EQUALS(expected, tok(code, dinit(CheckOptions, $.templateFullRebuild = true)));
        }
        {
            // a twice declared function template - the definition and the second
            // declaration are removed, the first declaration remains
            const char code[] = "template<class T> void f(T);\n"
                                "template<class T> void f(T);\n"
                                "template<class T> void f(T x) { (void)x; }\n"
                                "void g(int i) { f(i); }";
            const std::string expected = tok(code);
            ASSERT(expected.find("template < class T > void f ( T ) ; void f<int> ( int ) ;") != std::string::npos);
            ASSERT_EQUALS(expected, tok(code, dinit(CheckOptions, $.templateFullRebuild = true)));
        }
    }

    void templateTypeDeductionMultiPass()
    { // a pending deduction seen in the first simplifier pass must survive the later
      // passes (the nested class template forces a second pass): the deferred removal of
      // the instantiated f<int> declaration depends on it, otherwise the declaration is
      // left in the token list and f(x) is never deduced
        const char code[] = "template<class T> struct S { T t; };\n"
                            "template<class T> struct U { S<T> s; };\n"
                            "template<class T> void f(T t) {}\n"
                            "void g(int x) { U<int> u; f(1); f(x); }";
        const char exp[] = "struct S<int> ; "
                           "struct U<int> ; "
                           "void f<int> ( int t ) ; "
                           "void g ( int x ) { U<int> u ; f<int> ( 1 ) ; f<int> ( x ) ; } "
                           "void f<int> ( int t ) { } "
                           "struct U<int> { S<int> s ; } ; "
                           "struct S<int> { int t ; } ;";
        ASSERT_EQUALS(exp, tok(code));
        ASSERT_EQUALS("", errout_str());
    }

    void templateTypeDeductionNested()
    { // a call inside a function body that a deduction instantiated has no symbol
      // database scope yet when it is seen - the deduction must be retried in the next
      // round instead of being given up
        {
            const char code[] = "template<class T> T twice(T t) { return t * 2; }\n"
                                "template<class T> T thrice(T t) { return twice(t) + t; }\n"
                                "int g(int a) { return thrice(a); }";
            const char exp[] = "int twice<int> ( int t ) ; "
                               "int thrice<int> ( int t ) ; "
                               "int g ( int a ) { return thrice<int> ( a ) ; } "
                               "int thrice<int> ( int t ) { return twice<int> ( t ) + t ; } "
                               "int twice<int> ( int t ) { return t * 2 ; }";
            ASSERT_EQUALS(exp, tok(code));
            ASSERT_EQUALS(exp, tok(code, dinit(CheckOptions, $.templateFullRebuild = true)));
            ASSERT_EQUALS("", errout_str());
        }
        { // three levels, each one needs another round
            const char code[] = "template<class T> T a(T t) { return t; }\n"
                                "template<class T> T b(T t) { return a(t); }\n"
                                "template<class T> T c(T t) { return b(t); }\n"
                                "long g(long x) { return c(x); }";
            const char exp[] = "long a<long> ( long t ) ; "
                               "long b<long> ( long t ) ; "
                               "long c<long> ( long t ) ; "
                               "long g ( long x ) { return c<long> ( x ) ; } "
                               "long c<long> ( long t ) { return b<long> ( t ) ; } "
                               "long b<long> ( long t ) { return a<long> ( t ) ; } "
                               "long a<long> ( long t ) { return t ; }";
            ASSERT_EQUALS(exp, tok(code));
            ASSERT_EQUALS(exp, tok(code, dinit(CheckOptions, $.templateFullRebuild = true)));
            ASSERT_EQUALS("", errout_str());
        }
        { // the nested call uses a different type than the outer one
            const char code[] = "template<class T> void sink(T t) { (void)t; }\n"
                                "template<class T> void outer(T t) { sink(&t); }\n"
                                "void g(int x) { outer(x); }";
            const char exp[] = "void sink<int*> ( int * t ) ; "
                               "void outer<int> ( int t ) ; "
                               "void g ( int x ) { outer<int> ( x ) ; } "
                               "void outer<int> ( int t ) { sink<int*> ( & t ) ; } "
                               "void sink<int*> ( int * t ) { ( void ) t ; }";
            ASSERT_EQUALS(exp, tok(code));
            ASSERT_EQUALS(exp, tok(code, dinit(CheckOptions, $.templateFullRebuild = true)));
            ASSERT_EQUALS("", errout_str());
        }
    }

    void templateTypeDeductionOutOfLine()
    { // the out of line definition is already qualified with the class and the
      // namespace - the instantiation must not get the qualification a second time,
      // otherwise the body is not a member function body and the members used in it
      // get no variable id
        {
            const char code[] = "namespace N {\n"
                                "struct C {\n"
                                "    template<class T> T m(T t);\n"
                                "    int x;\n"
                                "    int use(int i) { return m(i); }\n"
                                "};\n"
                                "}\n"
                                "template<class T> T N::C::m(T t) { return t + x; }";
            // the incremental setVarId() gives the new tokens ids above the existing ones
            const char exp[] = "namespace N { "
                               "struct C { "
                               "int m<int> ( int t@5 ) ; "
                               "int x@2 ; "
                               "int use ( int i@3 ) { return m<int> ( i@3 ) ; } "
                               "} ; "
                               "} "
                               "int N :: C :: m<int> ( int t@6 ) { return t@6 + x@2 ; }";
            ASSERT_EQUALS(exp, tokVarId(code));
            const char expFullRebuild[] = "namespace N { "
                                          "struct C { "
                                          "int m<int> ( int t@1 ) ; "
                                          "int x@2 ; "
                                          "int use ( int i@3 ) { return m<int> ( i@3 ) ; } "
                                          "} ; "
                                          "} "
                                          "int N :: C :: m<int> ( int t@4 ) { return t@4 + x@2 ; }";
            ASSERT_EQUALS(expFullRebuild, tokVarId(code, dinit(CheckOptions, $.templateFullRebuild = true)));
        }
        { // explicit template arguments: same expansion
            const char code[] = "namespace N {\n"
                                "struct C {\n"
                                "    template<class T> T m(T t);\n"
                                "    int x;\n"
                                "    int use(int i) { return m<int>(i); }\n"
                                "};\n"
                                "}\n"
                                "template<class T> T N::C::m(T t) { return t + x; }";
            const char exp[] = "namespace N { "
                               "struct C { "
                               "int m<int> ( int t@1 ) ; "
                               "int x@2 ; "
                               "int use ( int i@3 ) { return m<int> ( i@3 ) ; } "
                               "} ; "
                               "} "
                               "int N :: C :: m<int> ( int t@4 ) { return t@4 + x@2 ; }";
            ASSERT_EQUALS(exp, tokVarId(code));
        }
        { // the definition is qualified with the class only: the namespace is added
          // (the instantiation is appended after the namespace, like all instantiations)
            const char code[] = "namespace N {\n"
                                "struct C {\n"
                                "    template<class T> T m(T t);\n"
                                "    int x;\n"
                                "    int use(int i) { return m(i); }\n"
                                "};\n"
                                "template<class T> T C::m(T t) { return t + x; }\n"
                                "}";
            const char exp[] = "namespace N { "
                               "struct C { "
                               "int m<int> ( int t@1 ) ; "
                               "int x@2 ; "
                               "int use ( int i@3 ) { return m<int> ( i@3 ) ; } "
                               "} ; "
                               "} "
                               "int N :: C :: m<int> ( int t@4 ) { return t@4 + x@2 ; }";
            ASSERT_EQUALS(exp, tokVarId(code, dinit(CheckOptions, $.templateFullRebuild = true)));
            ASSERT(tokVarId(code).find("int N :: C :: m<int> ( int t@6 ) { return t@6 + x@2 ; }") != std::string::npos);
        }
        { // three levels of nesting
            const char code[] = "namespace A { namespace B {\n"
                                "struct C {\n"
                                "    template<class T> T m(T t);\n"
                                "    int x;\n"
                                "    int use(int i) { return m(i); }\n"
                                "};\n"
                                "} }\n"
                                "template<class T> T A::B::C::m(T t) { return t + x; }";
            const char exp[] = "namespace A { namespace B { "
                               "struct C { "
                               "int m<int> ( int t@1 ) ; "
                               "int x@2 ; "
                               "int use ( int i@3 ) { return m<int> ( i@3 ) ; } "
                               "} ; "
                               "} } "
                               "int A :: B :: C :: m<int> ( int t@4 ) { return t@4 + x@2 ; }";
            ASSERT_EQUALS(exp, tokVarId(code, dinit(CheckOptions, $.templateFullRebuild = true)));
            ASSERT(tokVarId(code).find("int A :: B :: C :: m<int> ( int t@6 ) { return t@6 + x@2 ; }") != std::string::npos);
        }
    }

    void templateTypeDeductionShadowedType()
    { // the instantiation is declared in the scope of the template: when the name of
      // the deduced type means another type there, the type must be written with a
      // leading "::", otherwise the instantiation uses the wrong type
        { // a global type shadowed by a type in the namespace of the template
            const char code[] = "struct S { int a[10]; };\n"
                                "namespace X {\n"
                                "struct S { int a[2]; };\n"
                                "template<class T> int f(const T& t) { return t.a[5]; }\n"
                                "int g(const ::S& s) { return f(s); }\n"
                                "}";
            const char exp[] = "struct S { int a [ 10 ] ; } ; "
                               "namespace X { "
                               "struct S { int a [ 2 ] ; } ; "
                               "int f<::S> ( const :: S & t ) ; "
                               "int g ( const :: S & s ) { return f<::S> ( s ) ; } "
                               "} "
                               "int X :: f<::S> ( const :: S & t ) { return t . a [ 5 ] ; }";
            ASSERT_EQUALS(exp, tok(code));
            ASSERT_EQUALS(exp, tok(code, dinit(CheckOptions, $.templateFullRebuild = true)));
        }
        { // a partly qualified name: the first scope name is shadowed
            const char code[] = "namespace N { struct S { int a[10]; }; }\n"
                                "namespace X {\n"
                                "namespace N { struct S { int a[2]; }; }\n"
                                "template<class T> int f(const T& t) { return t.a[5]; }\n"
                                "int g(const ::N::S& s) { return f(s); }\n"
                                "}";
            const char exp[] = "namespace N { struct S { int a [ 10 ] ; } ; } "
                               "namespace X { "
                               "namespace N { struct S { int a [ 2 ] ; } ; } "
                               "int f<::N::S> ( const :: N :: S & t ) ; "
                               "int g ( const :: N :: S & s ) { return f<::N::S> ( s ) ; } "
                               "} "
                               "int X :: f<::N::S> ( const :: N :: S & t ) { return t . a [ 5 ] ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
        { // an explicitly qualified call from outside the namespace
            const char code[] = "struct S { int a[10]; };\n"
                                "namespace X {\n"
                                "struct S { int a[2]; };\n"
                                "template<class T> int f(const T& t) { return t.a[5]; }\n"
                                "}\n"
                                "int g(const S& s) { return X::f(s); }";
            const char exp[] = "struct S { int a [ 10 ] ; } ; "
                               "namespace X { "
                               "struct S { int a [ 2 ] ; } ; "
                               "int f<::S> ( const :: S & t ) ; "
                               "} "
                               "int g ( const S & s ) { return X :: f<::S> ( s ) ; } "
                               "int X :: f<::S> ( const :: S & t ) { return t . a [ 5 ] ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
        { // the type in the namespace itself is not shadowed: no leading "::"
            const char code[] = "namespace X {\n"
                                "struct S { int a[10]; };\n"
                                "template<class T> int f(const T& t) { return t.a[5]; }\n"
                                "int g(const S& s) { return f(s); }\n"
                                "}";
            const char exp[] = "namespace X { "
                               "struct S { int a [ 10 ] ; } ; "
                               "int f<X::S> ( const X :: S & t ) ; "
                               "int g ( const S & s ) { return f<X::S> ( s ) ; } "
                               "} "
                               "int X :: f<X::S> ( const X :: S & t ) { return t . a [ 5 ] ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
        { // a member template: nested types of the class and of its base classes shadow
            const char code[] = "struct S { int a[10]; };\n"
                                "struct Base { struct S { int a[2]; }; };\n"
                                "struct C : Base {\n"
                                "    template<class T> int f(const T& t) { return t.a[5]; }\n"
                                "    int g(const ::S& s) { return f(s); }\n"
                                "};";
            const char exp[] = "struct S { int a [ 10 ] ; } ; "
                               "struct Base { struct S { int a [ 2 ] ; } ; } ; "
                               "struct C : Base { "
                               "int f<::S> ( const :: S & t ) ; "
                               "int g ( const :: S & s ) { return f<::S> ( s ) ; } "
                               "} ; "
                               "int C :: f<::S> ( const :: S & t ) { return t . a [ 5 ] ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
    }

    void templateTypeDeductionRecursion()
    { // a call of the template inside its own body must not be renamed to the
      // instantiation being expanded - the argument types may differ
        { // the recursive call instantiates another type
            const char code[] = "template<class T> int f2(T t) { long l = 0; return f2(l); }\n"
                                "int g(int i) { return f2(i); }";
            const char exp[] = "int f2<int> ( int t ) ; "
                               "int f2<long> ( long t ) ; "
                               "int g ( int i ) { return f2<int> ( i ) ; } "
                               "int f2<int> ( int t ) { long l ; l = 0 ; return f2<long> ( l ) ; } "
                               "int f2<long> ( long t ) { long l ; l = 0 ; return f2<long> ( l ) ; }";
            ASSERT_EQUALS(exp, tok(code));
            ASSERT_EQUALS(exp, tok(code, dinit(CheckOptions, $.templateFullRebuild = true)));
        }
        { // explicit template arguments at the call site: same expansion
            const char code[] = "template<class T> int f2(T t) { long l = 0; return f2(l); }\n"
                                "int g(int i) { return f2<int>(i); }";
            const char exp[] = "int f2<int> ( int t ) ; "
                               "int f2<long> ( long t ) ; "
                               "int g ( int i ) { return f2<int> ( i ) ; } "
                               "int f2<int> ( int t ) { long l ; l = 0 ; return f2<long> ( l ) ; } "
                               "int f2<long> ( long t ) { long l ; l = 0 ; return f2<long> ( l ) ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
        { // a literal argument
            const char code[] = "template<class T> int f(T t) { return f(\"x\"); }\n"
                                "int g(int i) { return f(i); }";
            const char exp[] = "int f<int> ( int t ) ; "
                               "int f<constchar*> ( const char * t ) ; "
                               "int g ( int i ) { return f<int> ( i ) ; } "
                               "int f<int> ( int t ) { return f<constchar*> ( \"x\" ) ; } "
                               "int f<constchar*> ( const char * t ) { return f<constchar*> ( \"x\" ) ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
        { // the recursion uses the same type
            const char code[] = "template<class T> int f(T t) { if (t) return f(t - 1); return 0; }\n"
                                "int g(int i) { return f(i); }";
            const char exp[] = "int f<int> ( int t ) ; "
                               "int g ( int i ) { return f<int> ( i ) ; } "
                               "int f<int> ( int t ) { if ( t ) { return f<int> ( t - 1 ) ; } return 0 ; }";
            ASSERT_EQUALS(exp, tok(code));
            ASSERT_EQUALS(exp, tok(code, dinit(CheckOptions, $.templateFullRebuild = true)));
        }
        { // a declaration that deduction does not handle (T&&): the recursive call is
          // renamed to the instantiation as before, it would stay unresolved otherwise
            const char code[] = "template<class T> int f(T&& t) { return f(1); }\n"
                                "int g(int i) { return f<int>(i); }";
            const char exp[] = "int f<int> ( int && t ) ; "
                               "int g ( int i ) { return f<int> ( i ) ; } "
                               "int f<int> ( int && t ) { return f<int> ( 1 ) ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
    }

    void templateTypeDeductionRecursiveInstantiation()
    { // #15372: the template declaration stays while a deduction is pending. The
      // recursive instantiation in the copy has no constant template argument and must
      // not be expanded in the later passes: each copy would add one more level
        { // the template argument is an alias that is simplified after the first pass
            const char code[] = "template<class T> T f(unsigned long n) {\n"
                                "    using U = std::make_unsigned_t<T>;\n"
                                "    return n == 0 ? 0 : static_cast<T>(f<U>(n - 1));\n"
                                "}\n"
                                "template<class T> unsigned long id(T v) { return v; }\n"
                                "unsigned long g(unsigned v) { return f<unsigned long>(id(v)); }";
            const char exp[] = "unsigned long f<unsignedlong> ( unsigned long n ) ; "
                               "unsigned long id<unsignedint> ( unsigned int v ) ; "
                               "unsigned long g ( unsigned int v ) { return f<unsignedlong> ( id<unsignedint> ( v ) ) ; } "
                               "unsigned long f<unsignedlong> ( unsigned long n ) { "
                               "return n == 0 ? 0 : static_cast < unsigned long > ( f < std :: make_unsigned_t < unsigned long > > ( n - 1 ) ) ; "
                               "} "
                               "unsigned long id<unsignedint> ( unsigned int v ) { return v ; }";
            ASSERT_EQUALS(exp, tok(code, dinit(CheckOptions, $.debugwarnings = true)));
            ASSERT_EQUALS("", errout_str());
            ASSERT_EQUALS(exp, tok(code, dinit(CheckOptions, $.templateFullRebuild = true)));
        }
        { // the template argument is a dependent name
            const char code[] = "struct A { using PREV = A; static int get(); };\n"
                                "struct B { using PREV = A; static int get(); };\n"
                                "template<class P, class RT> RT f(int v) {\n"
                                "    if (P::get() == v)\n"
                                "        return RT();\n"
                                "    return f<typename P::PREV, RT>(v);\n"
                                "}\n"
                                "template<class T> T id(T x) { return x; }\n"
                                "int g(int v) { return f<B, int>(id(v)); }";
            const char exp[] = "struct A { static int get ( ) ; } ; "
                               "struct B { static int get ( ) ; } ; "
                               "int f<B,int> ( int v ) ; "
                               "int id<int> ( int x ) ; "
                               "int g ( int v ) { return f<B,int> ( id<int> ( v ) ) ; } "
                               "int f<B,int> ( int v ) { "
                               "if ( B :: get ( ) == v ) { "
                               "return int ( ) ; } "
                               "return f < B :: PREV , int > ( v ) ; "
                               "} "
                               "int id<int> ( int x ) { return x ; }";
            ASSERT_EQUALS(exp, tok(code, dinit(CheckOptions, $.debugwarnings = true)));
            ASSERT_EQUALS("", errout_str());
            ASSERT_EQUALS(exp, tok(code, dinit(CheckOptions, $.templateFullRebuild = true)));
        }
        { // a class template that is instantiated in a body created by deduction
            const char code[] = "template<class T> struct W { T t; };\n"
                                "template<class T> struct S { S<W<T>>* next; T value; };\n"
                                "template<class T> int f(T x) { S<T> s; s.value = x; return s.value; }\n"
                                "int g(int v) { return f(v); }";
            const char exp[] = "struct W<int> ; "
                               "struct S<int> ; "
                               "int f<int> ( int x ) ; "
                               "int g ( int v ) { return f<int> ( v ) ; } "
                               "int f<int> ( int x ) { S<int> s ; s . value = x ; return s . value ; } "
                               "struct S<int> { S < W<int> > * next ; int value ; } ; "
                               "struct W<int> { int t ; } ;";
            ASSERT_EQUALS(exp, tok(code, dinit(CheckOptions, $.debugwarnings = true)));
            ASSERT_EQUALS("", errout_str());
            ASSERT_EQUALS(exp, tok(code, dinit(CheckOptions, $.templateFullRebuild = true)));
        }
        { // a recursive instantiation with a constant template argument is still expanded
            const char code[] = "template<int N> int f(int x) { return N * f<N - 1>(x); }\n"
                                "template<> int f<0>(int x) { return x; }\n"
                                "template<class T> T id(T x) { return x; }\n"
                                "int g(int v) { return f<2>(id(v)); }";
            const char exp[] = "int f<0> ( int x ) ; "
                               "int f<2> ( int x ) ; "
                               "int f<1> ( int x ) ; "
                               "int f<0> ( int x ) { return x ; } "
                               "int id<int> ( int x ) ; "
                               "int g ( int v ) { return f<2> ( id<int> ( v ) ) ; } "
                               "int f<2> ( int x ) { return 2 * f<1> ( x ) ; } "
                               "int f<1> ( int x ) { return 1 * f<0> ( x ) ; } "
                               "int id<int> ( int x ) { return x ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
        { // the recursive instantiation is created after the copy, by simplifyUsing()
            const char code[] = "template<class T> struct W { T t; };\n"
                                "template<class T> int f(int n) { using R = decltype(f<W<T>>(n)); R r = 0; return r; }\n"
                                "template<class T> T id(T x) { return x; }\n"
                                "void h(long v) { f<char>(1); id(v); }";
            const char exp[] = "struct W<char> ; "
                               "int f<char> ( int n ) ; "
                               "long id<long> ( long x ) ; "
                               "void h ( long v ) { f<char> ( 1 ) ; id<long> ( v ) ; } "
                               "int f<char> ( int n ) { decltype ( f < W<char> > ( n ) ) r ; r = 0 ; return r ; } "
                               "struct W<char> { char t ; } ; "
                               "long id<long> ( long x ) { return x ; }";
            ASSERT_EQUALS(exp, tok(code, dinit(CheckOptions, $.debugwarnings = true)));
            ASSERT_EQUALS("", errout_str());
            ASSERT_EQUALS(exp, tok(code, dinit(CheckOptions, $.templateFullRebuild = true)));
        }
        { // no recursion: a template that was instantiated before is used with explicit
          // template arguments in a body that a later deduction round creates
            const char code[] = "template<class T> T f(T x) { return x; }\n"
                                "template<class T> T g(T x) { return f<T*>(&x) ? x : x; }\n"
                                "template<class T> T k(T x) { return g(x); }\n"
                                "void h(long v) { f<char>('a'); k(v); }";
            const char exp[] = "char f<char> ( char x ) ; "
                               "long * f<long*> ( long * x ) ; "
                               "long g<long> ( long x ) ; "
                               "long k<long> ( long x ) ; "
                               "void h ( long v ) { f<char> ( 'a' ) ; k<long> ( v ) ; } "
                               "char f<char> ( char x ) { return x ; } "
                               "long k<long> ( long x ) { return g<long> ( x ) ; } "
                               "long g<long> ( long x ) { return f<long*> ( & x ) ? x : x ; } "
                               "long * f<long*> ( long * x ) { return x ; }";
            ASSERT_EQUALS(exp, tok(code, dinit(CheckOptions, $.debugwarnings = true)));
            ASSERT_EQUALS("", errout_str());
            ASSERT_EQUALS(exp, tok(code, dinit(CheckOptions, $.templateFullRebuild = true)));
        }
        { // no recursion: the template arguments of the usage in the copy of another
          // template are known one pass after the template was instantiated
            const char code[] = "template<class T> struct W { T t; };\n"
                                "template<class T> int f(int n);\n"
                                "template<class T> int g(int n) { using U = W<T>; return f<U>(n); }\n"
                                "template<class T> int f(int n) { T t; return n; }\n"
                                "template<class T> T id(T x) { return x; }\n"
                                "void h(long v) { f<char>(1); g<int>(1); id(v); }";
            const char exp[] = "struct W<int> ; "
                               "int f<char> ( int n ) ; int f<W<int>> ( int n ) ; "
                               "int g<int> ( int n ) ; "
                               "long id<long> ( long x ) ; "
                               "void h ( long v ) { f<char> ( 1 ) ; g<int> ( 1 ) ; id<long> ( v ) ; } "
                               "int f<char> ( int n ) { char t ; return n ; } "
                               "int g<int> ( int n ) { return f<W<int>> ( n ) ; } "
                               "int f<W<int>> ( int n ) { W<int> t ; return n ; } "
                               "struct W<int> { int t ; } ; "
                               "long id<long> ( long x ) { return x ; }";
            ASSERT_EQUALS(exp, tok(code, dinit(CheckOptions, $.debugwarnings = true)));
            ASSERT_EQUALS("", errout_str());
            ASSERT_EQUALS(exp, tok(code, dinit(CheckOptions, $.templateFullRebuild = true)));
        }
        { // no recursion: another template with the same name
            const char code[] = "struct X {};\n"
                                "template<class T> int f(T* x) { return f<T, int>(x, 0); }\n"
                                "template<class T, class U> int f(T* x, U y) { return y; }\n"
                                "template<class T> T id(T x) { return x; }\n"
                                "void h(long v, X* p) { f<X>(p); id(v); }";
            const char exp[] = "struct X { } ; "
                               "int f<X> ( X * x ) ; "
                               "int f<X,int> ( X * x , int y ) ; "
                               "long id<long> ( long x ) ; "
                               "void h ( long v , X * p ) { f<X> ( p ) ; id<long> ( v ) ; } "
                               "int f<X> ( X * x ) { return f<X,int> ( x , 0 ) ; } "
                               "int f<X,int> ( X * x , int y ) { return y ; } "
                               "long id<long> ( long x ) { return x ; }";
            ASSERT_EQUALS(exp, tok(code, dinit(CheckOptions, $.debugwarnings = true)));
            ASSERT_EQUALS("", errout_str());
            ASSERT_EQUALS(exp, tok(code, dinit(CheckOptions, $.templateFullRebuild = true)));
        }
    }

    void templateTypeDeductionMutualRecursion()
    { // #15372: a template whose declaration stays for a pending deduction is expanded in
      // one pass only. The instantiations that are left are not expanded in a later pass
      // or type deduction round: each one would add one more level
        { // the template arguments are dependent names
            const char code[] = "struct X { using PREV = X; };\n"
                                "template<class P> int b(int v);\n"
                                "template<class P> int a(int v) { return v ? 0 : b<typename P::PREV>(v); }\n"
                                "template<class P> int b(int v) { return v ? 1 : a<typename P::PREV>(v); }\n"
                                "template<class T> T id(T x) { return x; }\n"
                                "int g(int v) { return a<X>(id(v)); }";
            const char exp[] = "struct X { } ; "
                               "int b<X::PREV> ( int v ) ; "
                               "int a<X> ( int v ) ; "
                               "int id<int> ( int x ) ; "
                               "int g ( int v ) { return a<X> ( id<int> ( v ) ) ; } "
                               "int a<X> ( int v ) { return v ? 0 : b<X::PREV> ( v ) ; } "
                               "int b<X::PREV> ( int v ) { return v ? 1 : a < X :: PREV :: PREV > ( v ) ; } "
                               "int id<int> ( int x ) { return x ; }";
            ASSERT_EQUALS(exp, tok(code, dinit(CheckOptions, $.debugwarnings = true)));
            ASSERT_EQUALS("", errout_str());
            ASSERT_EQUALS(exp, tok(code, dinit(CheckOptions, $.templateFullRebuild = true)));
        }
        { // the template arguments are aliases that are simplified after each pass
            const char code[] = "template<class T> struct W { T t; };\n"
                                "template<class T> int b(int n);\n"
                                "template<class T> int a(int n) { using U = W<T>; return n ? b<U>(n - 1) : 0; }\n"
                                "template<class T> int b(int n) { using V = W<T>; return n ? a<V>(n - 1) : 0; }\n"
                                "template<class T> T id(T x) { return x; }\n"
                                "int g(int v) { return a<int>(id(v)); }";
            const char exp[] = "struct W<int> ; struct W<W<int>> ; "
                               "int b<W<int>> ( int n ) ; "
                               "int a<int> ( int n ) ; "
                               "int id<int> ( int x ) ; "
                               "int g ( int v ) { return a<int> ( id<int> ( v ) ) ; } "
                               "int a<int> ( int n ) { return n ? ( b<W<int>> ( n - 1 ) ) : 0 ; } "
                               "int b<W<int>> ( int n ) { return n ? ( a < W<W<int>> > ( n - 1 ) ) : 0 ; } "
                               "struct W<int> { int t ; } ; struct W<W<int>> { W<int> t ; } ; "
                               "int id<int> ( int x ) { return x ; }";
            ASSERT_EQUALS(exp, tok(code, dinit(CheckOptions, $.debugwarnings = true)));
            ASSERT_EQUALS("", errout_str());
            ASSERT_EQUALS(exp, tok(code, dinit(CheckOptions, $.templateFullRebuild = true)));
        }
        { // the first instantiation is a call with deduced template arguments
            const char code[] = "template<class T> struct W { T t; };\n"
                                "template<class T> int b(T x, int n);\n"
                                "template<class T> int a(T x, int n) { return n ? b<W<T>>(W<T>{x}, n - 1) : 0; }\n"
                                "template<class T> int b(T x, int n) { return n ? a<W<T>>(W<T>{x}, n - 1) : 0; }\n"
                                "int g(int v) { return a(v, 3); }";
            const char exp[] = "struct W<int> ; "
                               "struct W<W<int>> ; "
                               "int b<W<int>> ( W<int> x , int n ) ; "
                               "int a<int> ( int x , int n ) ; "
                               "int g ( int v ) { return a<int> ( v , 3 ) ; } "
                               "int a<int> ( int x , int n ) { return n ? ( b<W<int>> ( W<int> { x } , n - 1 ) ) : 0 ; } "
                               "struct W<int> { int t ; } ; "
                               "int b<W<int>> ( W<int> x , int n ) { return n ? ( a < W<W<int>> > ( W<W<int>> { x } , n - 1 ) ) : 0 ; } "
                               "struct W<W<int>> { W<int> t ; } ;";
            ASSERT_EQUALS(exp, tok(code, dinit(CheckOptions, $.debugwarnings = true)));
            ASSERT_EQUALS("", errout_str());
            ASSERT_EQUALS(exp, tok(code, dinit(CheckOptions, $.templateFullRebuild = true)));
        }
        { // three templates
            const char code[] = "template<class T> struct W { T t; };\n"
                                "template<class T> int b(int n);\n"
                                "template<class T> int c(int n);\n"
                                "template<class T> int a(int n) { return n ? b<W<T>>(n - 1) : 0; }\n"
                                "template<class T> int b(int n) { return n ? c<W<T>>(n - 1) : 0; }\n"
                                "template<class T> int c(int n) { return n ? a<W<T>>(n - 1) : 0; }\n"
                                "template<class T> T id(T x) { return x; }\n"
                                "int g(int v) { return a<int>(id(v)); }";
            const char exp[] = "struct W<int> ; "
                               "int b<W<int>> ( int n ) ; "
                               "int c<W<W<int>>> ( int n ) ; "
                               "int a<int> ( int n ) ; "
                               "int id<int> ( int x ) ; "
                               "int g ( int v ) { return a<int> ( id<int> ( v ) ) ; } "
                               "int a<int> ( int n ) { return n ? ( b<W<int>> ( n - 1 ) ) : 0 ; } "
                               "struct W<int> { int t ; } ; "
                               "int b<W<int>> ( int n ) { return n ? ( c<W<W<int>>> ( n - 1 ) ) : 0 ; } "
                               "int c<W<W<int>>> ( int n ) { return n ? ( a < W < W < W<int> > > > ( n - 1 ) ) : 0 ; } "
                               "int id<int> ( int x ) { return x ; }";
            ASSERT_EQUALS(exp, tok(code, dinit(CheckOptions, $.debugwarnings = true)));
            ASSERT_EQUALS("", errout_str());
            ASSERT_EQUALS(exp, tok(code, dinit(CheckOptions, $.templateFullRebuild = true)));
        }
    }

    void templateTypeDeductionRemainingCalls()
    { // a call whose template arguments can not be deduced - in an uninstantiated class
      // template here - refers to the generic definition: it must not be removed after
      // another call instantiated the template
        {
            const char code[] = "template<class T> int get(const T& t) { return t.count; }\n"
                                "template<class U> struct Box { U item; int count; int size() const { return get(*this); } };\n"
                                "struct Bag { int count; };\n"
                                "int total(const Bag& b) { return get(b); }";
            const char exp[] = "int get<Bag> ( const Bag & t ) ; "
                               "template < class T > int get ( const T & t ) { return t . count ; } "
                               "template < class U > struct Box { U item ; int count ; int size ( ) const { return get ( * this ) ; } } ; "
                               "struct Bag { int count ; } ; "
                               "int total ( const Bag & b ) { return get<Bag> ( b ) ; } "
                               "int get<Bag> ( const Bag & t ) { return t . count ; }";
            ASSERT_EQUALS(exp, tok(code));
            ASSERT_EQUALS(exp, tok(code, dinit(CheckOptions, $.templateFullRebuild = true)));
        }
        { // explicit template arguments: same result
            const char code[] = "template<class T> int get(const T& t) { return t.count; }\n"
                                "template<class U> struct Box { U item; int count; int size() const { return get(*this); } };\n"
                                "struct Bag { int count; };\n"
                                "int total(const Bag& b) { return get<Bag>(b); }";
            const char exp[] = "int get<Bag> ( const Bag & t ) ; "
                               "template < class T > int get ( const T & t ) { return t . count ; } "
                               "template < class U > struct Box { U item ; int count ; int size ( ) const { return get ( * this ) ; } } ; "
                               "struct Bag { int count ; } ; "
                               "int total ( const Bag & b ) { return get<Bag> ( b ) ; } "
                               "int get<Bag> ( const Bag & t ) { return t . count ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
        { // a forward declaration is kept with the definition
            const char code[] = "template<class T> int get(const T& t);\n"
                                "template<class T> int get(const T& t) { return t.count; }\n"
                                "template<class U> struct Box { int count; int size() const { return get(*this); } };\n"
                                "struct Bag { int count; };\n"
                                "int total(const Bag& b) { return get(b); }";
            const std::string result = tok(code);
            ASSERT(result.find("template < class T > int get ( const T & t ) ;") != std::string::npos);
            ASSERT(result.find("template < class T > int get ( const T & t ) { return t . count ; }") != std::string::npos);
            ASSERT(result.find("int get<Bag> ( const Bag & t ) { return t . count ; }") != std::string::npos);
        }
        { // when all calls are instantiated the generic definition is removed as before; a
          // function with the same name in another class is not a call
            const char code[] = "template<class T> int get(const T& t) { return t.count; }\n"
                                "struct Other { int get(int x); };\n"
                                "struct Bag { int count; };\n"
                                "int total(const Bag& b) { return get(b); }";
            const char exp[] = "int get<Bag> ( const Bag & t ) ; "
                               "struct Other { int get ( int x ) ; } ; "
                               "struct Bag { int count ; } ; "
                               "int total ( const Bag & b ) { return get<Bag> ( b ) ; } "
                               "int get<Bag> ( const Bag & t ) { return t . count ; }";
            ASSERT_EQUALS(exp, tok(code));
        }
    }

    void templateTypeDeductionClassMembers()
    { // a pending deduction (id) keeps function templates until the deduction rounds are
      // done - but not the out of line members of a class template: those are expanded
      // with their class, and keeping them lets the bogus instantiation V<U> (from the
      // parameter of the member template) copy them as well
        const char code[] = "template<class T> struct V {\n"
                            "    V();\n"
                            "    V(T i);\n"
                            "    template<class U> V(const V<U>& r);\n"
                            "    T m;\n"
                            "};\n"
                            "template<class T> V<T>::V() : m(0) {}\n"
                            "template<class T> V<T>::V(T newI) : m(newI) {}\n"
                            "template<class T> template<class U> V<T>::V(const V<U>& r) : m(r.m) {}\n"
                            "template<class T> T id(T x) { return x; }\n"
                            "using VF = V<float>;\n"
                            "float f(const VF& v) { return VF(v.m).m; }\n"
                            "float g(float x) { return id(x); }";
        for (const bool fullRebuild : { false, true }) {
            const std::string result = tok(code, dinit(CheckOptions, $.templateFullRebuild = fullRebuild));
            ASSERT_EQUALS(std::string::npos, result.find("template < class T > V < T > :: V ("));
            ASSERT_EQUALS(std::string::npos, result.find("V<U> :: V<U> ( )"));
            ASSERT_EQUALS(std::string::npos, result.find("V<U> :: V<U> ( U newI )"));
            ASSERT(result.find("V<float> :: V<float> ( float newI ) : m ( newI ) { }") != std::string::npos);
            ASSERT(result.find("float id<float> ( float x ) { return x ; }") != std::string::npos);
        }
    }

    void templateTypeDeductionEnum()
    {
        { // an enum variable has the ValueType of the underlying integer type - the enum
          // itself must be deduced so the instantiation is not merged with f<int>
            const char code[] = "template<class T> void f(T t) {}\n"
                                "enum E { a, b };\n"
                                "enum class C { x, y };\n"
                                "namespace N { struct A { enum class M { m }; }; enum G { g }; }\n"
                                "void g(E e, C c, N::A::M m, N::G ng, int i) {\n"
                                "    f(e); f(c); f(m); f(ng); f(i); f(a); f(C::y); f(&e);\n"
                                "}";
            const char exp[] = "void f<E> ( E t ) ; "
                               "void f<C> ( C t ) ; "
                               "void f<N::A::M> ( N :: A :: M t ) ; "
                               "void f<N::G> ( N :: G t ) ; "
                               "void f<int> ( int t ) ; "
                               "void f<E*> ( E * t ) ; "
                               "enum E { a , b } ; "
                               "enum class C { x , y } ; "
                               "namespace N { struct A { enum class M { m } ; } ; enum G { g } ; } "
                               "void g ( E e , C c , N :: A :: M m , N :: G ng , int i ) { "
                               "f<E> ( e ) ; f<C> ( c ) ; f<N::A::M> ( m ) ; f<N::G> ( ng ) ; f<int> ( i ) ; "
                               "f<E> ( a ) ; f<C> ( C :: y ) ; f<E*> ( & e ) ; "
                               "} "
                               "void f<E> ( E t ) { } "
                               "void f<C> ( C t ) { } "
                               "void f<N::A::M> ( N :: A :: M t ) { } "
                               "void f<N::G> ( N :: G t ) { } "
                               "void f<int> ( int t ) { } "
                               "void f<E*> ( E * t ) { }";
            ASSERT_EQUALS(exp, tok(code));
            ASSERT_EQUALS("", errout_str());
        }
        { // the explicit specialization for the enum is used
            const char code[] = "template<class T> int f(T t) { return 0; }\n"
                                "enum E { a, b };\n"
                                "template<> int f<E>(E t) { return 1; }\n"
                                "void g(E e, int i) { f(e); f(i); }";
            const char exp[] = "int f<E> ( E t ) ; "
                               "int f<int> ( int t ) ; "
                               "enum E { a , b } ; "
                               "int f<E> ( E t ) { return 1 ; } "
                               "void g ( E e , int i ) { f<E> ( e ) ; f<int> ( i ) ; } "
                               "int f<int> ( int t ) { return 0 ; }";
            ASSERT_EQUALS(exp, tok(code));
            ASSERT_EQUALS("", errout_str());
        }
        { // reference and pointer parameter shapes
            const char code[] = "template<class T> void f(const T& t) {}\n"
                                "template<class T> void h(T* t) {}\n"
                                "enum class E { a, b };\n"
                                "void g(const E& e, E* p) { f(e); h(p); }";
            const char exp[] = "void f<E> ( const E & t ) ; "
                               "void h<E> ( E * t ) ; "
                               "enum class E { a , b } ; "
                               "void g ( const E & e , E * p ) { f<E> ( e ) ; h<E> ( p ) ; } "
                               "void h<E> ( E * t ) { } "
                               "void f<E> ( const E & t ) { }";
            ASSERT_EQUALS(exp, tok(code));
            ASSERT_EQUALS("", errout_str());
        }
        { // local and anonymous enums cannot be named - no deduction
            const char code[] = "template<class T> void f(T t) {}\n"
                                "void g() { enum L { l } v; f(v); enum { anon } w; f(w); }";
            const char exp[] = "template < class T > void f ( T t ) { } "
                               "void g ( ) { enum L { l } ; enum L v ; f ( v ) ; enum Anonymous0 { anon } ; enum Anonymous0 w ; f ( w ) ; }";
            ASSERT_EQUALS(exp, tok(code));
            ASSERT_EQUALS("", errout_str());
        }
    }

    void templateTypeDeductionArray()
    { // the ValueType of an array has the dimensions as pointer levels. A reference
      // parameter binds the array itself (T = int[3]) and a multidimensional array decays
      // only its outermost dimension - neither is a pointer type, so bail out
        const char code[] = "template<class T> void f(T& x) {}\n"
                            "template<class T> void g(const T& x) {}\n"
                            "template<class T> void h(T* x) {}\n"
                            "template<class T> void k(T x) {}\n"
                            "struct S { int m[2]; };\n"
                            "void test(S s, S* p, bool c) {\n"
                            "    int a[3]; int b[2][3]; int* q[2]; int i;\n"
                            "    f(a); g(a); f(b); h(b); k(b); f(s.m); f(p->m); f(&a); f(q); f(*b); g(c ? a : a);\n"
                            "    f(i); h(a); k(a); f(a[0]); h(b[0]); k(q); h(&a[0]); k(&i);\n"
                            "}";
        // the generic definitions stay because of the calls that are not deduced
        const char exp[] = "void f<int> ( int & x ) ; "
                           "template < class T > void f ( T & x ) { } "
                           "template < class T > void g ( const T & x ) { } "
                           "void h<int> ( int * x ) ; "
                           "template < class T > void h ( T * x ) { } "
                           "void k<int*> ( int * x ) ; void k<int**> ( int * * x ) ; "
                           "template < class T > void k ( T x ) { } "
                           "struct S { int m [ 2 ] ; } ; "
                           "void test ( S s , S * p , bool c ) { "
                           "int a [ 3 ] ; int b [ 2 ] [ 3 ] ; int * q [ 2 ] ; int i ; "
                           "f ( a ) ; g ( a ) ; f ( b ) ; h ( b ) ; k ( b ) ; f ( s . m ) ; f ( p . m ) ; f ( & a ) ; f ( q ) ; f ( * b ) ; g ( c ? a : a ) ; "
                           "f<int> ( i ) ; h<int> ( a ) ; k<int*> ( a ) ; f<int> ( a [ 0 ] ) ; h<int> ( b [ 0 ] ) ; k<int**> ( q ) ; h<int> ( & a [ 0 ] ) ; k<int*> ( & i ) ; "
                           "} "
                           "void k<int*> ( int * x ) { } void k<int**> ( int * * x ) { } "
                           "void h<int> ( int * x ) { } "
                           "void f<int> ( int & x ) { }";
        ASSERT_EQUALS(exp, tok(code));
        ASSERT_EQUALS("", errout_str());
    }

    void templateTypeDeductionConstPointer()
    {
        // T must not include the const that the parameter already provides ("f<int>" for a
        // "const int *" argument), otherwise every T local of the instantiation becomes a
        // constant. The const at the other pointer levels is part of T.
        {
            const char code[] = "template<class T> void f(const T* p) {}\n"
                                "template<class T> void h(T* p) {}\n"
                                "void g(const int* a, int* b, const int** c, int* const* d, const char* const e) {\n"
                                "    f(a); f(b); f(c); f(d); f(e); h(a); h(b); h(d);\n"
                                "}";
            const char exp[] = "void f<int> ( const int * p ) ; "
                               "void f<constint*> ( const int * const * p ) ; "
                               "void f<int*> ( int * const * p ) ; "
                               "void f<char> ( const char * p ) ; "
                               "void h<constint> ( const int * p ) ; "
                               "void h<int> ( int * p ) ; "
                               "void h<int*const> ( int * const * p ) ; "
                               "void g ( const int * a , int * b , const int * * c , int * const * d , const char * const e ) { "
                               "f<int> ( a ) ; f<int> ( b ) ; f<constint*> ( c ) ; f<int*> ( d ) ; f<char> ( e ) ; "
                               "h<constint> ( a ) ; h<int> ( b ) ; h<int*const> ( d ) ; "
                               "} "
                               "void h<constint> ( const int * p ) { } "
                               "void h<int> ( int * p ) { } "
                               "void h<int*const> ( int * const * p ) { } "
                               "void f<int> ( const int * p ) { } "
                               "void f<constint*> ( const int * const * p ) { } "
                               "void f<int*> ( int * const * p ) { } "
                               "void f<char> ( const char * p ) { }";
            ASSERT_EQUALS(exp, tok(code));
            ASSERT_EQUALS("", errout_str());
        }
    }

    void templateTypeDeductionFunctionPointer()
    { // the ValueType of a pointer to a function or to a member is the pointee type with an
      // extra pointer level ("int *" for both "int (*)(int)" and "int S::*") - no deduction
        const char code[] = "template<class T> int f(T x) { return 0; }\n"
                            "struct S { int a; int (*cb)(int); };\n"
                            "int test(int (*cb)(int), int S::*pm, S s, int* p, int (&rf)(int)) {\n"
                            "    int (**pcb)(int); int (*cbs[2])(int); auto apm = &S::a;\n"
                            "    f(cb); f(rf); f(*pcb); f(cbs[0]); f(pm); f(&S::a); f(s.cb); f(apm); return f(p);\n"
                            "}";
        const char exp[] = "int f<int*> ( int * x ) ; "
                           "template < class T > int f ( T x ) { return 0 ; } "
                           "struct S { int a ; int ( * cb ) ( int ) ; } ; "
                           "int test ( int ( * cb ) ( int ) , int S :: * pm , S s , int * p , int ( & rf ) ( int ) ) { "
                           "int ( * * pcb ) ( int ) ; int ( * cbs [ 2 ] ) ( int ) ; auto apm ; apm = & S :: a ; "
                           "f ( cb ) ; f ( rf ) ; f ( * pcb ) ; f ( cbs [ 0 ] ) ; f ( pm ) ; f ( & S :: a ) ; f ( s . cb ) ; f ( apm ) ; return f<int*> ( p ) ; "
                           "} "
                           "int f<int*> ( int * x ) { return 0 ; }";
        ASSERT_EQUALS(exp, tok(code));
        ASSERT_EQUALS("", errout_str());
    }

    void templateTypeDeductionPointerToArray()
    { // the ValueType of a pointer to an array ("int ( * p ) [ 3 ]") is "int * *", the same
      // as for a pointer to a pointer, and pointer arithmetic decays only the outermost
      // dimension of an array
        const char code[] = "template<class T> void f(T x) {}\n"
                            "template<class T> void h(T* x) {}\n"
                            "template<class T> void r(T& x) {}\n"
                            "struct S { int (*pa)[3]; int* ap[2]; };\n"
                            "void test(S s, bool c) {\n"
                            "    int a[3]; int b[2][3]; int* q[2]; int (*p)[3] = &a;\n"
                            "    f(p); h(p); r(*p); f(s.pa); f(b + 1); f(p++); f(c ? p : p); f(&*p);\n"
                            "    f(*p); r((*p)[0]); f(a + 1); h(b[0] + 1); f(q + 1); f(s.ap); f(*(b + 1));\n"
                            "}";
        // the generic definitions stay because of the calls that are not deduced
        const char exp[] = "void f<int*> ( int * x ) ; void f<int**> ( int * * x ) ; "
                           "template < class T > void f ( T x ) { } "
                           "void h<int> ( int * x ) ; "
                           "template < class T > void h ( T * x ) { } "
                           "void r<int> ( int & x ) ; "
                           "template < class T > void r ( T & x ) { } "
                           "struct S { int ( * pa ) [ 3 ] ; int * ap [ 2 ] ; } ; "
                           "void test ( S s , bool c ) { "
                           "int a [ 3 ] ; int b [ 2 ] [ 3 ] ; int * q [ 2 ] ; int ( * p ) [ 3 ] = & a ; "
                           "f ( p ) ; h ( p ) ; r ( * p ) ; f ( s . pa ) ; f ( b + 1 ) ; f ( p ++ ) ; f ( c ? p : p ) ; f ( & * p ) ; "
                           "f<int*> ( * p ) ; r<int> ( ( * p ) [ 0 ] ) ; f<int*> ( a + 1 ) ; h<int> ( b [ 0 ] + 1 ) ; f<int**> ( q + 1 ) ; f<int**> ( s . ap ) ; f<int*> ( * ( b + 1 ) ) ; "
                           "} "
                           "void r<int> ( int & x ) { } "
                           "void h<int> ( int * x ) { } "
                           "void f<int*> ( int * x ) { } void f<int**> ( int * * x ) { }";
        ASSERT_EQUALS(exp, tok(code));
        ASSERT_EQUALS("", errout_str());
    }

    void templateTypeDeductionMemberCall()
    {
        { // a free template with the same name and arity is not what "r . check ( p )" calls
            const char code[] = "template<class T> void check(T* x) { (void)x; }\n"
                                "struct Range { template<class T> bool check(T x) { return x != 1000; } };\n"
                                "bool g(Range& r, unsigned char* p) { return r.check(p); }";
            const char exp[] = "template < class T > void check ( T * x ) { ( void ) x ; } "
                               "struct Range { bool check<unsignedchar*> ( unsigned char * x ) ; } ; "
                               "bool g ( Range & r , unsigned char * p ) { return r . check<unsignedchar*> ( p ) ; } "
                               "bool Range :: check<unsignedchar*> ( unsigned char * x ) { return x != 1000 ; }";
            ASSERT_EQUALS(exp, tok(code));
            ASSERT_EQUALS("", errout_str());
        }
        { // a literal argument: the free template is not considered either
            const char code[] = "template<class T> void check(T* x) { (void)x; }\n"
                                "struct Range { template<class T> bool check(T x) { return x != 1000; } };\n"
                                "bool g(Range& r) { return r.check(5); }";
            const char exp[] = "template < class T > void check ( T * x ) { ( void ) x ; } "
                               "struct Range { bool check<int> ( int x ) ; } ; "
                               "bool g ( Range & r ) { return r . check<int> ( 5 ) ; } "
                               "bool Range :: check<int> ( int x ) { return x != 1000 ; }";
            ASSERT_EQUALS(exp, tok(code));
            ASSERT_EQUALS("", errout_str());
        }
        { // the type of the object is unknown: nothing is deduced, the call is not rewritten
            const char code[] = "template<class T> T f(T x) { return 10 / x; }\n"
                                "int g(Unknown& o) { int a = 0; return o.f(a); }";
            const char exp[] = "template < class T > T f ( T x ) { return 10 / x ; } "
                               "int g ( Unknown & o ) { int a ; a = 0 ; return o . f ( a ) ; }";
            ASSERT_EQUALS(exp, tok(code));
            ASSERT_EQUALS("", errout_str());
        }
        { // object, pointer, dereferenced pointer, smart pointer, derived object: the member template is found
            const char code[] = "struct P { template<class T> int f(T x) { return x; } };\n"
                                "struct Q : P {};\n"
                                "int g(P& p, P* q, std::shared_ptr<P> sp, Q& d, int* ip) {\n"
                                "    return p.f(ip) + q->f(ip) + (*q).f(ip) + sp->f(ip) + d.f(ip);\n"
                                "}";
            const char exp[] = "struct P { int f<int*> ( int * x ) ; } ; "
                               "struct Q : P { } ; "
                               "int g ( P & p , P * q , std :: shared_ptr < P > sp , Q & d , int * ip ) { "
                               "return p . f<int*> ( ip ) + q . f<int*> ( ip ) + ( * q ) . f<int*> ( ip ) + sp . f<int*> ( ip ) + d . P :: f<int*> ( ip ) ; "
                               "} "
                               "int P :: f<int*> ( int * x ) { return x ; }";
            ASSERT_EQUALS(exp, tok(code));
            ASSERT_EQUALS("", errout_str());
        }
        { // a container is not a class with member templates; a smart pointer's own members are not deduced
            const char code[] = "template<class T> int f(T x) { return x; }\n"
                                "int g(std::vector<int>& v, std::shared_ptr<int> sp, int* ip) { return v.f(ip) + sp.f(ip); }";
            const char exp[] = "template < class T > int f ( T x ) { return x ; } "
                               "int g ( std :: vector < int > & v , std :: shared_ptr < int > sp , int * ip ) { return v . f ( ip ) + sp . f ( ip ) ; }";
            ASSERT_EQUALS(exp, tok(code));
            ASSERT_EQUALS("", errout_str());
        }
    }

    void simplifyTemplateArgs1() {
        ASSERT_EQUALS("foo<2> = 2 ; foo<2> ;", tok("template<int N> foo = N; foo < ( 2 ) >;\n"));
        ASSERT_EQUALS("foo<2> = 2 ; foo<2> ;", tok("template<int N> foo = N; foo < 1 + 1 >;\n"));
        ASSERT_EQUALS("foo<2> = 2 ; foo<2> ;", tok("template<int N> foo = N; foo < ( 1 + 1 ) >;\n"));

        ASSERT_EQUALS("foo<2,2> = 4 ; foo<2,2> ;", tok("template<int N, int M> foo = N * M; foo < ( 2 ), ( 2 ) >;\n"));
        ASSERT_EQUALS("foo<2,2> = 4 ; foo<2,2> ;", tok("template<int N, int M> foo = N * M; foo < 1 + 1, 1 + 1 >;\n"));
        ASSERT_EQUALS("foo<2,2> = 4 ; foo<2,2> ;", tok("template<int N, int M> foo = N * M; foo < ( 1 + 1 ), ( 1 + 1 ) >;\n"));

        ASSERT_EQUALS("foo<true> = true ; foo<true> ;", tok("template<bool N> foo = N; foo < true ? true : false >;\n"));
        ASSERT_EQUALS("foo<false> = false ; foo<false> ;", tok("template<bool N> foo = N; foo < false ? true : false >;\n"));
        ASSERT_EQUALS("foo<true> = true ; foo<true> ;", tok("template<bool N> foo = N; foo < 1 ? true : false >;\n"));
        ASSERT_EQUALS("foo<false> = false ; foo<false> ;", tok("template<bool N> foo = N; foo < 0 ? true : false >;\n"));
        ASSERT_EQUALS("foo<true> = true ; foo<true> ;", tok("template<bool N> foo = N; foo < (1 + 1 ) ? true : false >;\n"));
        ASSERT_EQUALS("foo<false> = false ; foo<false> ;", tok("template<bool N> foo = N; foo < ( 1 - 1) ? true : false >;\n"));
    }

    void simplifyTemplateArgsInvalidCharLiteral() {
        ASSERT_EQUALS("struct V<('\\s'==1)> ; V<('\\s'==1)> v ; struct V<('\\s'==1)> { } ;",
                      tok("template<bool B> struct V {};\n"
                          "V<('\\s' == 1)> v;\n"));
    }

    void simplifyTemplateArgs2() {
        const char code[] = "template<bool T> struct a_t { static const bool t = T; };\n"
                            "typedef a_t<sizeof(void*) == sizeof(char)> a;\n"
                            "void foo() { bool b = a::t; }\n";
        const char expected[] = "struct a_t<false> ; "
                                "void foo ( ) { bool b ; b = a_t<false> :: t ; } "
                                "struct a_t<false> { static const bool t = false ; } ;";
        ASSERT_EQUALS(expected, tok(code));
    }

    void simplifyTemplateArgs3() { // #11418
        const char code[] = "template <class T> struct S {};\n"
                            "template<typename T>\n"
                            "T f() {}\n"
                            "template<typename T, typename U>\n"
                            "void g() {\n"
                            "    S<decltype(true ? f<T>() : f<U>())> s1;\n"
                            "    S<decltype(false ? f<T>() : f<U>())> s2;\n"
                            "}\n"
                            "void h() {\n"
                            "    g<int, char>();\n"
                            "}\n";
        const char expected[] = "struct S<decltype((f<int>()))> ; "
                                "struct S<decltype(f<char>())> ; "
                                "int f<int> ( ) ; "
                                "char f<char> ( ) ; "
                                "void g<int,char> ( ) ; "
                                "void h ( ) { g<int,char> ( ) ; } "
                                "void g<int,char> ( ) { "
                                "S<decltype((f<int>()))> s1 ; "
                                "S<decltype(f<char>())> s2 ; "
                                "} "
                                "int f<int> ( ) { } "
                                "char f<char> ( ) { } "
                                "struct S<decltype((f<int>()))> { } ; "
                                "struct S<decltype(f<char>())> { } ;";
        ASSERT_EQUALS(expected, tok(code));
    }

    void template_variadic_1() { // #9144
        const char code[] = "template <typename...> struct e {};\n"
                            "static_assert(sizeof(e<>) == sizeof(e<int,int>), \"\");\n";
        const char expected[] = "struct e<> ; struct e<int,int> ; "
                                "static_assert ( sizeof ( e<> ) == sizeof ( e<int,int> ) , \"\" ) ; "
                                "struct e<> { } ; struct e<int,int> { } ;";
        ASSERT_EQUALS(expected, tok(code));
    }

    void template_variadic_2() { // #4349
        const char code[] = "template<typename T, typename... Args>\n"
                            "void printf(const char *s, T value, Args... args) {}\n"
                            "\n"
                            "int main() {\n"
                            "    printf<int, float>(\"\", foo, bar);\n"
                            "}\n";
        const char expected[] = "void printf<int,float> ( const char * s , int value , float ) ; "
                                "int main ( ) { printf<int,float> ( \"\" , foo , bar ) ; } "
                                "void printf<int,float> ( const char * s , int value , float ) { }";
        ASSERT_EQUALS(expected, tok(code));
    }

    void template_variadic_3() { // #6172
        const char code[] = "template<int N, int ... M> struct A {\n"
                            "  static void foo() {\n"
                            "    int i = N;\n"
                            "  }\n"
                            "};\n"
                            "void bar() {\n"
                            "  A<0>::foo();\n"
                            "}\n";
        const char expected[] = "struct A<0> ; "
                                "void bar ( ) { A<0> :: foo ( ) ; } "
                                "struct A<0> { static void foo ( ) { int i ; i = ( int ) 0 ; } } ;";
        ASSERT_EQUALS(expected, tok(code));
    }

    void template_variadic_4() { // #11763
        const char code[] = "template <int... N>\n"
                            "class E {\n"
                            "    template <int... I>\n"
                            "    int f(int n, std::integer_sequence<int, I...>) {\n"
                            "        return (((I == n) ? N : 0) + ...);\n"
                            "    }\n"
                            "};\n"
                            "E<1, 3> e;\n";
        const char expected[] = "class E<1,3> ; E<1,3> e ; "
                                "class E<1,3> { "
                                "template < int ... I > "
                                "int f ( int n , std :: integer_sequence < int , I ... > ) { "
                                "return ( ( ( I == n ) ? ( 1 , 3 ) : 0 ) + ... ) ; "  // TODO the simplification is not quite correct
                                "} "
                                "} ;";
        ASSERT_EQUALS(expected, tok(code));

        const char code2[] = "template <typename T>\n" // #13929
                             "struct S {};\n"
                             "template <typename T, template<typename...> typename C = S>\n"
                             "struct A {\n"
                             "    using x = C<T>;\n"
                             "};\n"
                             "A<int> a;\n";
        const char expected2[] = "template < typename T > "
                                 "struct S { } ; "
                                 "struct A<int,S> ; "
                                 "A<int,S> a ; "
                                 "struct A<int,S> { } ;";
        ASSERT_EQUALS(expected2, tok(code2));

        const char code3[] = "template <int... N>\n" // #14477
                             "    int f() {\n"
                             "    return (0 | ... | (1, 2, 4));\n"
                             "}\n"
                             "int main() {\n"
                             "    return f<1, 2, 4>();\n"
                             "}\n";
        const char expected3[] = "int f<1,2,4> ( ) ; "
                                 "int main ( ) { return f<1,2,4> ( ) ; } "
                                 "int f<1,2,4> ( ) { return ( 0 | ... | ( 1 , 2 , 4 ) ) ; }";
        ASSERT_EQUALS(expected3, tok(code3));
    }

    void template_variable_1() {
        {
            const char code[] = "template <int N> const int foo = N*N;\n"
                                "int x = foo<7>;\n";
            const char expected[] = "const int foo<7> = 49 ; "
                                    "int x ; x = foo<7> ;";
            ASSERT_EQUALS(expected, tok(code));
        }
        {
            const char code[] = "template <int> const int foo = 7;\n"
                                "int x = foo<7>;\n";
            const char expected[] = "const int foo<7> = 7 ; "
                                    "int x ; x = foo<7> ;";
            ASSERT_EQUALS(expected, tok(code));
        }
        {
            const char code[] = "template <int N = 7> const int foo = N*N;\n"
                                "int x = foo<7>;\n";
            const char expected[] = "const int foo<7> = 49 ; "
                                    "int x ; x = foo<7> ;";
            ASSERT_EQUALS(expected, tok(code));
        }
        {
            const char code[] = "template <int N = 7> const int foo = N*N;\n"
                                "int x = foo<>;\n";
            const char expected[] = "const int foo<7> = 49 ; "
                                    "int x ; x = foo<7> ;";
            ASSERT_EQUALS(expected, tok(code));
        }
    }

    void template_variable_2() {
        {
            const char code[] = "template<class T> constexpr T pi = T(3.1415926535897932385L);\n"
                                "float x = pi<float>;\n";
            const char expected[] = "constexpr float pi<float> = float ( 3.1415926535897932385L ) ; "
                                    "float x ; x = pi<float> ;";
            ASSERT_EQUALS(expected, tok(code));
        }
        {
            const char code[] = "template<class> constexpr float pi = float(3.1415926535897932385L);\n"
                                "float x = pi<float>;\n";
            const char expected[] = "constexpr float pi<float> = float ( 3.1415926535897932385L ) ; "
                                    "float x ; x = pi<float> ;";
            ASSERT_EQUALS(expected, tok(code));
        }
        {
            const char code[] = "template<class T = float> constexpr T pi = T(3.1415926535897932385L);\n"
                                "float x = pi<float>;\n";
            const char expected[] = "constexpr float pi<float> = float ( 3.1415926535897932385L ) ; "
                                    "float x ; x = pi<float> ;";
            ASSERT_EQUALS(expected, tok(code));
        }
        {
            const char code[] = "template<class T = float> constexpr T pi = T(3.1415926535897932385L);\n"
                                "float x = pi<>;\n";
            const char expected[] = "constexpr float pi<float> = float ( 3.1415926535897932385L ) ; "
                                    "float x ; x = pi<float> ;";
            ASSERT_EQUALS(expected, tok(code));
        }
    }

    void template_variable_3() {
        {
            const char code[] = "template<class T, int N> constexpr T foo = T(N*N);\n"
                                "float x = foo<float,7>;\n";
            const char expected[] = "constexpr float foo<float,7> = float ( 49 ) ; "
                                    "float x ; x = foo<float,7> ;";
            ASSERT_EQUALS(expected, tok(code));
        }
        {
            const char code[] = "template<class,int> constexpr float foo = float(7);\n"
                                "float x = foo<float,7>;\n";
            const char expected[] = "constexpr float foo<float,7> = float ( 7 ) ; "
                                    "float x ; x = foo<float,7> ;";
            ASSERT_EQUALS(expected, tok(code));
        }
        {
            const char code[] = "template<class T = float, int N = 7> constexpr T foo = T(7);\n"
                                "double x = foo<double, 14>;\n";
            const char expected[] = "constexpr double foo<double,14> = double ( 7 ) ; "
                                    "double x ; x = foo<double,14> ;";
            ASSERT_EQUALS(expected, tok(code));
        }
        {
            const char code[] = "template<class T = float, int N = 7> constexpr T foo = T(7);\n"
                                "float x = foo<>;\n";
            const char expected[] = "constexpr float foo<float,7> = float ( 7 ) ; "
                                    "float x ; x = foo<float,7> ;";
            ASSERT_EQUALS(expected, tok(code));
        }
        {
            const char code[] = "template<class T = float, int N = 7> constexpr T foo = T(7);\n"
                                "double x = foo<double>;\n";
            const char expected[] = "constexpr double foo<double,7> = double ( 7 ) ; "
                                    "double x ; x = foo<double,7> ;";
            ASSERT_EQUALS(expected, tok(code));
        }
    }

    void template_variable_4() {
        const char code[] = "template<typename T> void test() { }\n"
                            "template<typename T> decltype(test<T>)* foo = &(test<T>);\n"
                            "void bar() { foo<int>(); }\n";
        const char expected[] = "void test<int> ( ) ; "
                                "decltype ( test<int> ) * foo<int> = & ( test<int> ) ; "
                                "void bar ( ) { foo<int> ( ) ; } "
                                "void test<int> ( ) { }";
        ASSERT_EQUALS(expected, tok(code));
    }

    void simplifyDecltype() {
        const char code[] = "template<typename T> class type { };\n"
                            "type<decltype(true)> b;\n"
                            "type<decltype(0)> i;\n"
                            "type<decltype(0U)> ui;\n"
                            "type<decltype(0L)> l;\n"
                            "type<decltype(0UL)> ul;\n"
                            "type<decltype(0LL)> ll;\n"
                            "type<decltype(0ULL)> ull;\n"
                            "type<decltype(0.0)> d;\n"
                            "type<decltype(0.0F)> f;\n"
                            "type<decltype(0.0L)> ld;\n";
        const char expected[] = "class type<bool> ; "
                                "class type<int> ; "
                                "class type<unsignedint> ; "
                                "class type<long> ; "
                                "class type<unsignedlong> ; "
                                "class type<longlong> ; "
                                "class type<unsignedlonglong> ; "
                                "class type<double> ; "
                                "class type<float> ; "
                                "class type<longdouble> ; "
                                "type<bool> b ; "
                                "type<int> i ; "
                                "type<unsignedint> ui ; "
                                "type<long> l ; "
                                "type<unsignedlong> ul ; "
                                "type<longlong> ll ; "
                                "type<unsignedlonglong> ull ; "
                                "type<double> d ; "
                                "type<float> f ; "
                                "type<longdouble> ld ; "
                                "class type<bool> { } ; "
                                "class type<int> { } ; "
                                "class type<unsignedint> { } ; "
                                "class type<long> { } ; "
                                "class type<unsignedlong> { } ; "
                                "class type<longlong> { } ; "
                                "class type<unsignedlonglong> { } ; "
                                "class type<double> { } ; "
                                "class type<float> { } ; "
                                "class type<longdouble> { } ;";
        ASSERT_EQUALS(expected, tok(code));
    }

    void castInExpansion() {
        const char code[] = "template <int N> class C { };\n"
                            "template <typename TC> class Base {};\n"
                            "template <typename TC> class Derived : private Base<TC> {};\n"
                            "typedef Derived<C<static_cast<int>(-1)> > C_;\n"
                            "class C3 { C_ c; };\n";
        const char expected[] = "template < int N > class C { } ; "
                                "class Base<C<static_cast<int>(-1)>> ; "
                                "class Derived<C<static_cast<int>(-1)>> ; "
                                "class C3 { Derived<C<static_cast<int>(-1)>> c ; } ; "
                                "class Derived<C<static_cast<int>(-1)>> : private Base<C<static_cast<int>(-1)>> { } ; "
                                "class Base<C<static_cast<int>(-1)>> { } ;";
        ASSERT_EQUALS(expected, tok(code));
    }

    void fold_expression_1() {
        const char code[] = "template<typename... Args> bool all(Args... args) { return (... && args); }\n"
                            "x=all(true,false,true,true);\n";
        const char expected[] = "template < typename ... Args > bool all ( Args ... args ) { return ( __cppcheck_fold_&&__ ( args ... ) ) ; } x = all ( true , false , true , true ) ;";
        ASSERT_EQUALS(expected, tok(code));
    }

    void fold_expression_2() {
        const char code[] = "template<typename... Args> bool all(Args... args) { return (args && ...); }\n"
                            "x=all(true,false,true,true);\n";
        const char expected[] = "template < typename ... Args > bool all ( Args ... args ) { return ( __cppcheck_fold_&&__ ( args ... ) ) ; } x = all ( true , false , true , true ) ;";
        ASSERT_EQUALS(expected, tok(code));
    }

    void fold_expression_3() {
        const char code[] = "template<typename... Args> int foo(Args... args) { return (12 * ... * args); }\n"
                            "x=foo(1,2);\n";
        const char expected[] = "template < typename ... Args > int foo ( Args ... args ) { return ( __cppcheck_fold_*__ ( args ... ) ) ; } x = foo ( 1 , 2 ) ;";
        ASSERT_EQUALS(expected, tok(code));
    }

    void fold_expression_4() {
        const char code[] = "template<typename... Args> int foo(Args... args) { return (args * ... * 123); }\n"
                            "x=foo(1,2);\n";
        const char expected[] = "template < typename ... Args > int foo ( Args ... args ) { return ( __cppcheck_fold_*__ ( args ... ) ) ; } x = foo ( 1 , 2 ) ;";
        ASSERT_EQUALS(expected, tok(code));
    }

    void concepts1() {
        const char code[] = "template <my_concept T> void f(T v) {}\n"
                            "f<int>(123);\n";
        const char expected[] = "void f<int> ( int v ) ; f<int> ( 123 ) ; void f<int> ( int v ) { }";
        ASSERT_EQUALS(expected, tok(code));
    }

    void requires1() {
        const char code[] = "template <class T> requires my_concept<T> void f(T v) {}\n"
                            "f<int>(123);\n";
        const char expected[] = "void f<int> ( int v ) ; f<int> ( 123 ) ; void f<int> ( int v ) { }";
        ASSERT_EQUALS(expected, tok(code));
    }

    void requires2() {
        const char code[] = "template<class T> requires (sizeof(T) > 1 && get_value<T>()) void f(T v){}\n"
                            "f<int>(123);\n";
        const char expected[] = "void f<int> ( int v ) ; f<int> ( 123 ) ; void f<int> ( int v ) { }";
        ASSERT_EQUALS(expected, tok(code));
    }

    void requires3() {
        const char code[] = "template<class T> requires c1<T> && c2<T> void f(T v){}\n"
                            "f<int>(123);\n";
        const char expected[] = "void f<int> ( int v ) ; f<int> ( 123 ) ; void f<int> ( int v ) { }";
        ASSERT_EQUALS(expected, tok(code));
    }

    void requires4() {
        const char code[] = "template <class T> void f(T v) requires my_concept<T> {}\n"
                            "f<int>(123);\n";
        const char expected[] = "void f<int> ( int v ) ; f<int> ( 123 ) ; void f<int> ( int v ) { }";
        ASSERT_EQUALS(expected, tok(code));
    }

    void requires5() {
        const char code[] = "template <class T>\n"
                            "  requires requires (T x) { x + x; }\n"
                            "  T add(T a, T b) { return a + b; }\n"
                            "add<int>(123,456);\n";
        const char expected[] = "int add<int> ( int a , int b ) ; add<int> ( 123 , 456 ) ; int add<int> ( int a , int b ) { return a + b ; }";
        ASSERT_EQUALS(expected, tok(code));
    }

    void requires6() {
        const char code[] = "template <int N>\n" // #14982
                            "struct S {\n"
                            "  static void f() noexcept\n"
                            "    requires(N >= 5) {}\n"
                            "  void g() const\n"
                            "    requires(N >= 5) {}\n"
                            "};";
        const char expected[] = "template < int N > "
                                "struct S { "
                                "static void f ( ) noexcept { } "
                                "void g ( ) const { } "
                                "} ;";
        ASSERT_EQUALS(expected, tok(code));
    }

    void explicitBool1() {
        const char code[] = "class Fred { explicit(true) Fred(int); };\n";
        ASSERT_EQUALS("class Fred { explicit Fred ( int ) ; } ;", tok(code));
    }

    void explicitBool2() {
        const char code[] = "class Fred { explicit(false) Fred(int); };\n";
        ASSERT_EQUALS("class Fred { Fred ( int ) ; } ;", tok(code));
    }

    void templateArgPreserveType() { // #13882 - type of template argument
        const char code[] = "template <uint32_t x> class Test {\n"
                            "    uint32_t i = x;\n"
                            "};\n"
                            "Test<64> test;\n";
        ASSERT_EQUALS("class Test<64> ; "
                      "Test<64> test ; "
                      "class Test<64> { uint32_t i ; i = ( uint32_t ) 64 ; } ;",
                      tok(code));
    }

    void template_shift_negative() {
        // a large hex literal is not negative as a string but parses to a negative
        // bigint, so folding the shift in simplifyNumericCalculations would left-shift
        // a negative value / shift by a negative count, both UB. the operand must be
        // returned unchanged. parentheses are needed so the numeric folding is reached.
        const char code[] = "template <long long> struct S { };\n"
                            "S<(0x8000000000000000 << 1)> s1;\n"
                            "S<(1 << 0x8000000000000000)> s2;\n"
                            "S<(1 >> 0x8000000000000000)> s3;\n";
        const char expected[] = "struct S<9223372036854775808U> ; struct S<1> ; "
                                "S<9223372036854775808U> s1 ; S<1> s2 ; S<1> s3 ; "
                                "struct S<9223372036854775808U> { } ; struct S<1> { } ;";
        ASSERT_EQUALS(expected, tok(code));
    }

    void dumpTemplateArgFrom() {
        const char code[] = "template<class T> void foo(T t) {}\n"
                            "foo<int>(23);\n";
        const std::string d = dump(code);
        ASSERT(!d.empty());

        // Assert that first 'int' token has templateArg location info
        const std::string::size_type strpos1 = d.find(" str=\"int\" ");
        ASSERT(strpos1 < d.size());
        const std::string::size_type endpos1 = d.find('>', strpos1);
        const std::string::size_type templateArgPos1 = d.find(" templateArgFileIndex=\"0\" templateArgLineNumber=\"2\" templateArgColumn=\"5\"");
        ASSERT(templateArgPos1 > strpos1 && templateArgPos1 < endpos1);

        // Assert that second 'int' token has templateArg location info
        const std::string::size_type strpos2 = d.find(" str=\"int\" ", endpos1);
        ASSERT(strpos2 < d.size());
        const std::string::size_type endpos2 = d.find('>', strpos2);
        const std::string::size_type templateArgPos2 = d.find(" templateArgFileIndex=\"0\" templateArgLineNumber=\"2\" templateArgColumn=\"5\"", endpos1);
        ASSERT(templateArgPos2 > strpos2 && templateArgPos2 < endpos2);

        // Assert there is no further unexpected templateArg location info
        ASSERT(d.find(" templateArg", endpos2) == std::string::npos);
    }
};

REGISTER_TEST(TestSimplifyTemplate)
