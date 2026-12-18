/* -*- C++ -*-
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


//---------------------------------------------------------------------------
#ifndef templatesimplifierH
#define templatesimplifierH
//---------------------------------------------------------------------------

#include "config.h"

#include <cstdint>
#include <ctime>
#include <list>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

class ErrorLogger;
class Settings;
class SymbolDatabase;
class Token;
class Tokenizer;
class TokenList;
struct newInstantiation;

/// @addtogroup Core
/// @{

/** @brief Simplify templates from the preprocessed and partially simplified code. */
class CPPCHECKLIB TemplateSimplifier {
public:
    explicit TemplateSimplifier(Tokenizer &tokenizer);
    TemplateSimplifier(const TemplateSimplifier &) = delete;
    TemplateSimplifier &operator=(const TemplateSimplifier &) = delete;

    const std::string& dump() const {
        return mDump;
    }

    const std::map<std::string, std::set<std::string>>& getUsedVariables() const {
        return mUsedVariables;
    }

    /**
     */
    void checkComplicatedSyntaxErrorsInTemplates() const;

    /**
     * is the token pointing at a template parameters block
     * < int , 3 > => yes
     * \param tok start token that must point at "<"
     * \return number of parameters (invalid parameters => 0)
     */
    static unsigned int templateParameters(const Token *tok);

    /**
     * Token and its full scopename
     */
    class TokenAndName {
        Token *mToken;
        std::string mScope;
        std::string mName;
        std::string mFullName;
        const Token *mNameToken;
        const Token *mParamEnd;
        unsigned int mFlags;

        enum : std::uint16_t {
            fIsClass                 = (1 << 0), // class template
            fIsFunction              = (1 << 1), // function template
            fIsVariable              = (1 << 2), // variable template
            fIsAlias                 = (1 << 3), // alias template
            fIsSpecialization        = (1 << 4), // user specialized template
            fIsPartialSpecialization = (1 << 5), // user partial specialized template
            fIsForwardDeclaration    = (1 << 6), // forward declaration
            fIsVariadic              = (1 << 7), // variadic template
            fIsFriend                = (1 << 8), // friend template
            fFamilyMask              = (fIsClass | fIsFunction | fIsVariable)
        };

        void isClass(bool state) {
            setFlag(fIsClass, state);
        }
        void isFunction(bool state) {
            setFlag(fIsFunction, state);
        }
        void isVariable(bool state) {
            setFlag(fIsVariable, state);
        }
        void isAlias(bool state) {
            setFlag(fIsAlias, state);
        }
        void isSpecialization(bool state) {
            setFlag(fIsSpecialization, state);
        }
        void isPartialSpecialization(bool state) {
            setFlag(fIsPartialSpecialization, state);
        }
        void isForwardDeclaration(bool state) {
            setFlag(fIsForwardDeclaration, state);
        }
        void isVariadic(bool state) {
            setFlag(fIsVariadic, state);
        }
        void isFriend(bool state) {
            setFlag(fIsFriend, state);
        }

        /**
         * Get specified flag state.
         * @param flag flag to get state of
         * @return true if flag set or false in flag not set
         */
        bool getFlag(unsigned int flag) const {
            return ((mFlags & flag) != 0);
        }

        /**
         * Set specified flag state.
         * @param flag flag to set state
         * @param state new state of flag
         */
        void setFlag(unsigned int flag, bool state) {
            mFlags = state ? mFlags | flag : mFlags & ~flag;
        }

    public:
        /**
         * Constructor used for instantiations.
         * \param token template instantiation name token "name<...>"
         * \param scope full qualification of template(scope)
         */
        TokenAndName(Token *token, std::string scope);
        /**
         * Constructor used for declarations.
         * @param token template declaration token "template < ... >"
         * @param scope full qualification of template(scope)
         * @param nameToken template name token "template < ... > class name"
         * @param paramEnd template parameter end token ">"
         * @throws InternalError thrown on template issues
         */
        TokenAndName(Token *token, std::string scope, const Token *nameToken, const Token *paramEnd);
        TokenAndName(const TokenAndName& other);
        ~TokenAndName();

        bool operator == (const TokenAndName & rhs) const {
            return mToken == rhs.mToken && mScope == rhs.mScope && mName == rhs.mName && mFullName == rhs.mFullName &&
                   mNameToken == rhs.mNameToken && mParamEnd == rhs.mParamEnd && mFlags == rhs.mFlags;
        }

        std::string dump(const std::vector<std::string>& fileNames) const;

        // TODO: do not return non-const pointer from const object
        Token * token() const {
            return mToken;
        }
        void token(Token * token) {
            mToken = token;
        }
        const std::string & scope() const {
            return mScope;
        }
        const std::string & name() const {
            return mName;
        }
        const std::string & fullName() const {
            return mFullName;
        }
        const Token * nameToken() const {
            return mNameToken;
        }
        const Token * paramEnd() const {
            return mParamEnd;
        }
        void paramEnd(const Token *end) {
            mParamEnd = end;
        }

        bool isClass() const {
            return getFlag(fIsClass);
        }
        bool isFunction() const {
            return getFlag(fIsFunction);
        }
        bool isVariable() const {
            return getFlag(fIsVariable);
        }
        bool isAlias() const {
            return getFlag(fIsAlias);
        }
        bool isSpecialization() const {
            return getFlag(fIsSpecialization);
        }
        bool isPartialSpecialization() const {
            return getFlag(fIsPartialSpecialization);
        }
        bool isForwardDeclaration() const {
            return getFlag(fIsForwardDeclaration);
        }
        bool isVariadic() const {
            return getFlag(fIsVariadic);
        }
        bool isFriend() const {
            return getFlag(fIsFriend);
        }

        /**
         * Get alias start token.
         * template < ... > using X = foo < ... >;
         *                            ^
         * @return alias start token
         */
        const Token * aliasStartToken() const;

        /**
         * Get alias end token.
         * template < ... > using X = foo < ... >;
         *                                       ^
         * @return alias end token
         */
        const Token * aliasEndToken() const;

        /**
         * Is token an alias token?
         * template < ... > using X = foo < ... >;
         *                                   ^
         * @param tok token to check
         * @return true if alias token, false if not
         */
        bool isAliasToken(const Token *tok) const;

        /**
         * Is declaration the same family (class, function or variable).
         *
         * @param decl declaration to compare to
         * @return true if same family, false if different family
         */
        bool isSameFamily(const TemplateSimplifier::TokenAndName &decl) const {
            // Make sure a family flag is set and matches.
            // This works because at most only one flag will be set.
            return ((mFlags & fFamilyMask) && (decl.mFlags & fFamilyMask));
        }
    };

    /**
     * Find last token of a template declaration.
     * @param tok start token of declaration "template" or token after "template < ... >"
     * @return last token of declaration or nullptr if syntax error
     */
    static Token *findTemplateDeclarationEnd(Token *tok);
    static const Token *findTemplateDeclarationEnd(const Token *tok);

protected:
    /**
     * Match template declaration/instantiation
     * @param instance template instantiation
     * @param numberOfArguments number of template arguments
     * @param variadic last template argument is variadic
     * @param patternAfter pattern that must match the tokens after the ">"
     * @return match => true
     */
    static bool instantiateMatch(const Token *instance, std::size_t numberOfArguments, bool variadic, const char patternAfter[]);

public: // TODO: only needs to be public for tests
    /**
     * Match template declaration/instantiation
     * @param tok The ">" token e.g. before "class"
     * @return -1 to bail out or positive integer to identity the position
     * of the template name.
     */
    int getTemplateNamePosition(const Token *tok);

private:
    /**
     * Get class template name position
     * @param tok The ">" token e.g. before "class"
     * @param namepos return offset to name
     * @return true if name found, false if not
     * */
    static bool getTemplateNamePositionTemplateClass(const Token *tok, int &namepos);

    /**
     * Get function template name position
     * @param tok The ">" token
     * @param namepos return offset to name
     * @return true if name found, false if not
     * */
    static bool getTemplateNamePositionTemplateFunction(const Token *tok, int &namepos);

    /**
     * Get variable template name position
     * @param tok The ">" token
     * @param namepos return offset to name
     * @return true if name found, false if not
     * */
    static bool getTemplateNamePositionTemplateVariable(const Token *tok, int &namepos);

public:
    /**
     * Simplify templates
     * @param maxtime time when the simplification should be stopped
     */
    void simplifyTemplates(std::time_t maxtime);

    /**
     * Simplify templates again, using type information (AST, SymbolDatabase, ValueType)
     * to deduce the template arguments of function template calls such as "f(x)",
     * "f(x+y)" or "f(x.g())" from the types of the argument expressions.
     * @param maxtime time when the simplification should be stopped
     * @return true if the token list was changed
     */
    bool simplifyTemplatesUsingTypeInformation(std::time_t maxtime);

    /**
     * @return true when there are function template calls where the template arguments
     * could not be deduced yet but deduction may succeed once type information is
     * available (see simplifyTemplatesUsingTypeInformation).
     */
    bool hasPendingTypeDeductions() const {
        return mPendingTypeDeductions;
    }

    /**
     * Remove the instantiated function template declarations whose removal was deferred
     * while type deductions were pending.
     * @param symbolDatabase when given, its symbols for the removed declarations are
     * removed too (incremental update)
     * @return true if any tokens were removed
     */
    bool removeDeferredTemplateDeclarations(SymbolDatabase* symbolDatabase = nullptr);

    /** token ranges (first and last token) that were added to the token list by the
     * last simplifyTemplatesUsingTypeInformation() call */
    const std::vector<std::pair<Token*, Token*>>& newTokenRanges() const {
        return mNewTokenRanges;
    }

    /** name tokens of the specializations that the last
     * simplifyTemplatesUsingTypeInformation() call turned into normal functions */
    const std::vector<const Token*>& convertedSpecializations() const {
        return mConvertedSpecializations;
    }

    /** name tokens of the call sites that the last simplifyTemplatesUsingTypeInformation()
     * call changed (deduced template arguments and qualifications were inserted, or the
     * call was renamed to an instantiation) - the AST and the valuetypes of the
     * statements around them must be recreated */
    const std::vector<Token*>& dirtyCallSites() const {
        return mDirtyCallSites;
    }

    /** forget the recorded token changes, called when they have been consumed */
    void clearTokenChanges()
    {
        mNewTokenRanges.clear();
        mConvertedSpecializations.clear();
        mDirtyCallSites.clear();
    }

    /** true when the token changes made by the last simplifyTemplatesUsingTypeInformation()
     * call can be applied to the symbol database incrementally */
    bool incrementalUpdatePossible() const {
        return mIncrementalUpdatePossible;
    }

    /**
     * Simplify constant calculations such as "1+2" => "3"
     * @param tok start token
     * @return true if modifications to token-list are done.
     *         false if no modifications are done.
     * @throws InternalError thrown on division by zero in template instantiation
     */
    static bool simplifyNumericCalculations(Token *tok, bool isTemplate = true);

private:
    /**
     * Simplify constant calculations such as "1+2" => "3".
     * This also performs simple cleanup of parentheses etc.
     * @return true if modifications to token-list are done.
     *         false if no modifications are done.
     */
    bool simplifyCalculations(Token* frontToken = nullptr, const Token *backToken = nullptr, bool isTemplate = true) const;

    /** Simplify template instantiation arguments.
     * @param start first token of arguments
     * @param end token following last argument token
     */
    void simplifyTemplateArgs(Token *start, const Token *end, std::vector<newInstantiation>* newInst = nullptr);

    /**
     * Get template declarations
     * @return true if code has templates.
     */
    bool getTemplateDeclarations();

    /** Add template instantiation.
     * @param token first token of instantiation
     * @param scope scope of instantiation
     */
    void addInstantiation(Token *token, const std::string &scope);

    /** forget the template declarations, instantiations etc. collected by the previous
     * pass - they refer to a token list that has changed since */
    void clearPassState();

    /** the declarations of the templates that were expanded to get to a copy, the
     * template of the copy last */
    using Lineage = std::vector<TokenAndName>;

    class LineageMap {
    public:
        /** @return null when the token has no lineage */
        std::shared_ptr<const Lineage> get(const Token* tok) const;
        void set(Token* tok, std::shared_ptr<const Lineage> lineage);
    private:
        struct Entry {
            /** its token() is null when the token is gone, so that another token with
             * the same address is not mistaken for it */
            TokenAndName token;
            std::shared_ptr<const Lineage> lineage;
        };
        std::unordered_map<const Token *, Entry> mEntries;
    };

    /** Is the template already in the lineage of the copy that the instantiation is in?
     * Expanding it would add one more level of a recursion in every pass when the
     * declaration is not removed. */
    bool isRecursiveInstantiation(const TokenAndName& templateDeclaration, const Token* instantiationName) const;

    /** the token simplifications that run once before the template passes: "sizeof ...",
     * "typename", requires clauses and explicit(bool) are removed */
    void simplifyTemplateSyntax();

    /** deduceFunctionTemplateArguments() parse results, cached per declaration and
     * shared by the call sites of one pass */
    struct DeductionCache;

    /**
     * Deduce the template arguments of a function template call from the function
     * arguments and insert them after the name token: "f ( 1 )" => "f < int > ( 1 )".
     * Literal arguments are always handled; arbitrary argument expressions are handled
     * when type information is available (mUseTypeInformation). Sets
     * mPendingTypeDeductions when a deduction could succeed later with type information.
     * @param tok name token of the function call
     * @param qualification qualification of the call ("A :: B" for "A :: B :: f ( 1 )")
     * @param scopeName name of the scope the call is in
     * @param functionNameMap map with all function template declarations
     * @param deductionCache cache of the per declaration parse results
     * @return the qualification that was inserted at the call site: the scope of the
     * deduced declaration when it is in a base class, empty otherwise
     */
    std::string deduceFunctionTemplateArguments(Token* tok,
                                                const std::string& qualification,
                                                const std::string& scopeName,
                                                const std::multimap<std::string, const TokenAndName*>& functionNameMap,
                                                DeductionCache* deductionCache);

    /**
     * Remember that the given instantiated function template declaration should not be
     * removed from the token list yet because pending type deductions may instantiate
     * it again. It is removed later by removeDeferredTemplateDeclarations().
     */
    void deferRemoval(Token* declTok);

    /**
     * Are there calls of the function template left in the token list whose template
     * arguments could not be deduced ("f ( x )" in an uninstantiated template, or with
     * arguments of unknown type)? Those calls refer to the generic definition, so the
     * declaration must not be removed after the instantiation.
     */
    bool hasRemainingCalls(const TokenAndName& declaration) const;

    /**
     * Whether removing the given instantiated template declaration must be deferred
     * with deferRemoval() instead of removing it immediately.
     */
    bool shouldDeferRemoval(const TokenAndName& declaration) const;

    /** remember tokens that were added during a type-information round so the symbol
     * database can be updated incrementally */
    void rememberNewTokens(Token* first, Token* last);

    /** remember a call site whose statement was changed during a type-information round
     * so its AST and valuetypes can be recreated */
    void rememberDirtyCallSite(Token* nameTok);

    /**
     * Get template instantiations
     */
    void getTemplateInstantiations();

    /**
     * Fix forward declared default argument values by copying them
     * when they are not present in the declaration.
     */
    void fixForwardDeclaredDefaultArgumentValues();

    /**
     * simplify template instantiations (use default argument values)
     */
    void useDefaultArgumentValues();

    /**
     * simplify template instantiations (use default argument values)
     * @param declaration template declaration or forward declaration
     */
    void useDefaultArgumentValues(TokenAndName &declaration);

    /**
     * Try to locate a matching declaration for each user defined
     * specialization.
     */
    void getSpecializations();

    /**
     * Try to locate a matching declaration for each user defined
     * partial specialization.
     */
    void getPartialSpecializations();

    /**
     * simplify template aliases
     */
    void simplifyTemplateAliases();

    /**
     * Simplify templates : expand all instantiations for a template
     * @todo It seems that inner templates should be instantiated recursively
     * @param templateDeclaration template declaration
     * @param specializations template specializations (list each template name token)
     * @param maxtime time when the simplification will stop
     * @param expandedtemplates all templates that has been expanded so far. The full names are stored.
     * @return true if the template was instantiated
     */
    bool simplifyTemplateInstantiations(
        const TokenAndName &templateDeclaration,
        const std::list<const Token *> &specializations,
        std::time_t maxtime,
        std::set<std::string> &expandedtemplates);

    /**
     * Simplify templates : add namespace to template name
     * @param templateDeclaration template declaration
     * @param tok place to insert namespace
     */
    void addNamespace(const TokenAndName &templateDeclaration, const Token *tok);

    /**
     * Simplify templates : check if namespace already present
     * @param templateDeclaration template declaration
     * @param tok place to start looking for namespace
     * @return true if namespace already present
     */
    static bool alreadyHasNamespace(const TokenAndName &templateDeclaration, const Token *tok);

    /**
     * Expand a template. Create "expanded" class/function at end of tokenlist.
     * @param templateDeclaration               Template declaration information
     * @param templateInstantiation             Full name of template
     * @param typeParametersInDeclaration       The type parameters of the template
     * @param newName                           New name of class/function.
     * @param copy                              copy or expand in place
     */
    void expandTemplate(
        const TokenAndName &templateDeclaration,
        const TokenAndName &templateInstantiation,
        const std::vector<const Token *> &typeParametersInDeclaration,
        const std::string &newName,
        bool copy);

    /**
     * Replace all matching template usages  'Foo < int >' => 'Foo<int>'
     * @param instantiation Template instantiation information.
     * @param typeStringsUsedInTemplateInstantiation template parameters. list of token strings.
     * @param newName The new type name
     */
    void replaceTemplateUsage(const TokenAndName &instantiation,
                              const std::list<std::string> &typeStringsUsedInTemplateInstantiation,
                              const std::string &newName);

protected:
    /**
     * @brief TemplateParametersInDeclaration
     * @param tok  template < typename T, typename S >
     *                        ^ tok
     * @param typeParametersInDeclaration  template < typename T, typename S >
     *                                                         ^ [0]       ^ [1]
     */
    static void getTemplateParametersInDeclaration(
        const Token * tok,
        std::vector<const Token *> & typeParametersInDeclaration);

private:
    /**
     * Remove a specific "template < ..." template class/function
     */
    static bool removeTemplate(Token *tok, std::map<const Token*, Token*>* forwardDecls = nullptr);

    /** Syntax error
     * @throws InternalError thrown unconditionally
     */
    NORETURN static void syntaxError(const Token *tok);

    static bool matchSpecialization(
        const Token *templateDeclarationNameToken,
        const Token *templateInstantiationNameToken,
        const std::list<const Token *> & specializations);

    /*
     * Same as Token::eraseTokens() but tries to fix up lists with pointers to the deleted tokens.
     * @param begin Tokens after this will be erased.
     * @param end Tokens before this will be erased.
     */
    static void eraseTokens(Token *begin, const Token *end);

    /**
     * Delete specified token without invalidating pointer to following token.
     * tok will be invalidated.
     * @param tok token to delete
     */
    static void deleteToken(Token *tok);

    /**
     * Get the new token name.
     * @param tok2 name token
     * @param typeStringsUsedInTemplateInstantiation type strings use in template instantiation
     * @return new token name
     */
    std::string getNewName(
        Token *tok2,
        std::list<std::string> &typeStringsUsedInTemplateInstantiation);

    void printOut(
        const TokenAndName &tokenAndName,
        const std::string &indent = "    ") const;
    void printOut(const std::string &text = "") const;

    Tokenizer& mTokenizer;
    TokenList& mTokenList;
    const Settings& mSettings;
    ErrorLogger& mErrorLogger;
    bool mChanged{};
    /** true when type information (AST, SymbolDatabase, ValueType) is available for deduction */
    bool mUseTypeInformation = false;
    /** true when there are calls where deduction may succeed once type information is
     * available; sticky for one simplifyTemplates() call so a deferred removal always
     * implies a pending deduction */
    bool mPendingTypeDeductions = false;
    /** true when the current simplifyTemplatesUsingTypeInformation() call deduced something */
    bool mTypeDeductionsMade = false;
    /** names of all expanded instantiations; persists between simplifyTemplates() calls so a
     * later deduced instantiation reuses the existing expansion instead of duplicating it */
    std::set<std::string> mExpandedTemplateNames;
    /** instantiated function template declarations whose removal has been deferred */
    std::vector<Token*> mDeferredRemovals;
    /** token ranges added during type-information rounds (see newTokenRanges()) */
    std::vector<std::pair<Token*, Token*>> mNewTokenRanges;
    /** specializations that were turned into normal functions during type-information
     * rounds - their Function::templateDef must be cleared */
    std::vector<const Token*> mConvertedSpecializations;
    /** call sites changed during type-information rounds (see dirtyCallSites()) */
    std::vector<Token*> mDirtyCallSites;
    /** false when the current round made token changes that the incremental symbol
     * database update can not handle (class/variable/specialization instantiations,
     * type alias changes) */
    bool mIncrementalUpdatePossible = true;

    std::list<TokenAndName> mTemplateDeclarations;
    std::list<TokenAndName> mTemplateForwardDeclarations;
    std::map<const Token *, Token *> mTemplateForwardDeclarationsMap;
    std::map<const Token *, Token *> mTemplateSpecializationMap;
    std::map<const Token *, Token *> mTemplatePartialSpecializationMap;
    std::list<TokenAndName> mTemplateInstantiations;
    /** the lineage of each expanded copy, by its first token */
    LineageMap mCopyLineages;
    /** the lineage of the copy that an instantiation is in, by its name token */
    LineageMap mInstantiationLineages;
    std::list<TokenAndName> mInstantiatedTemplates;
    std::list<TokenAndName> mMemberFunctionsToDelete;
    std::vector<TokenAndName> mExplicitInstantiationsToDelete;
    std::vector<TokenAndName> mTypesUsedInTemplateInstantiation;
    std::unordered_map<const Token*, int> mTemplateNamePos;
    std::string mDump;

    std::map<std::string, std::set<std::string>> mUsedVariables;
};

/// @}
//---------------------------------------------------------------------------
#endif // templatesimplifierH
