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

#include "forwardanalyzer.h"

#include "analyzer.h"
#include "astutils.h"
#include "config.h"
#include "errorlogger.h"
#include "errortypes.h"
#include "mathlib.h"
#include "refthunk.h"
#include "settings.h"
#include "symboldatabase.h"
#include "token.h"
#include "tokenlist.h"
#include "utils.h"
#include "valueptr.h"

#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstdint>
#include <functional>
#include <list>
#include <memory>
#include <numeric>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

namespace {
    // A traversal walks one path through the code: the tracked value with the state assumed on the
    // way. Where the paths part, another path is walked on a fork().
    struct ForwardTraversal {
        enum class Progress : std::uint8_t { Continue, Break, Skip };
        ForwardTraversal(ValuePtr<Analyzer> analyzer, const TokenList& tokenList, ErrorLogger& errorLogger, const Settings& settings)
            : analyzer(std::move(analyzer)), tokenList(tokenList), errorLogger(errorLogger), settings(settings)
        {}

        // What became of the paths through a range
        struct Outcome {
            Analyzer::Action action = Analyzer::Action::None;
            // A path reached the end
            bool reached = false;
            // How each path that did not reach the end stopped
            std::vector<Analyzer::Terminate> stops;

            void reach(Analyzer::Action a) {
                action |= a;
                reached = true;
            }
            void stop(Analyzer::Action a, Analyzer::Terminate t) {
                action |= a;
                stops.push_back(t);
            }
            // The paths that stopped in a block of the range stopped in the range. If another path
            // covers the code they did not walk, only an escape or a changed value counts.
            void add(const Outcome& block, bool covered) {
                action |= block.action;
                for (Analyzer::Terminate t : block.stops) {
                    if (covered && t != Analyzer::Terminate::Escape && t != Analyzer::Terminate::Modified)
                        t = Analyzer::Terminate::None;
                    stops.push_back(t);
                }
            }
            // Paths that were followed to the end of the same range
            void join(const Outcome& paths) {
                add(paths, false);
                reached = reached || paths.reached;
            }
            bool hasEscape() const {
                return contains(stops, Analyzer::Terminate::Escape);
            }
            // Every path that did not reach the end escaped
            bool onlyEscapes() const {
                return std::all_of(stops.cbegin(), stops.cend(), [](Analyzer::Terminate t) {
                    return t == Analyzer::Terminate::Escape;
                });
            }
            bool allEscape() const {
                return !reached && !stops.empty() && onlyEscapes();
            }
            Analyzer::Terminate worst() const {
                Analyzer::Terminate result = Analyzer::Terminate::None;
                for (Analyzer::Terminate t : stops) {
                    if (rank(t) > rank(result))
                        result = t;
                }
                return result;
            }
            // A path stopped without walking the rest of the range
            bool unwalked() const {
                const Analyzer::Terminate t = worst();
                return t != Analyzer::Terminate::None && t != Analyzer::Terminate::Modified;
            }
            static int rank(Analyzer::Terminate t) {
                switch (t) {
                case Analyzer::Terminate::None:
                case Analyzer::Terminate::Escape:
                    return 0;
                case Analyzer::Terminate::Modified:
                    return 1;
                case Analyzer::Terminate::Conditional:
                    return 2;
                case Analyzer::Terminate::Inconclusive:
                    return 3;
                case Analyzer::Terminate::Bail:
                    return 4;
                }
                cppcheck::unreachable();
            }
        };

        ValuePtr<Analyzer> analyzer;
        RefThunk<const TokenList> tokenList;
        RefThunk<ErrorLogger> errorLogger;
        RefThunk<const Settings> settings;
        Analyzer::Action actions;
        // What the path does with the value
        enum class ValueMode : std::uint8_t {
            // Keeps it up to date and writes it to the tokens
            Write,
            // Keeps it up to date without writing it
            Track,
            // Walks on for what the code does to it
            Watch
        };
        ValueMode valueMode = ValueMode::Write;
        // What the path does where it stops
        enum class StopMode : std::uint8_t {
            // How it stops counts for the result of the walk
            Report,
            // As Report, but at an assignment it goes on as Track with the value that the assignment gives
            Follow,
            // How it stops does not count: the path has given the value up at a condition
            Ignore
        };
        StopMode stopMode = StopMode::Report;
        Analyzer::Terminate terminate = Analyzer::Terminate::None;
        std::vector<Token*> loopEnds;
        int branchCount = 0;
        // Nested condition-fork depth on this lineage (copied by fork()); bounds the fan-out.
        int forkDepth = 0;
        // Total forks of the traversal (shared via the fork() copy); backstop past the depth bound.
        std::shared_ptr<int> forkBudget = std::make_shared<int>(0);
        // The paths that parted from this one in the range being walked and do not go on with it
        Outcome parted;
        // The walk starts at an if or a loop with a value that holds on one side of its condition only
        struct StartCondition {
            const Token* condTok = nullptr;
            // The value holds in the block that is entered when the condition is true
            bool then = false;
            // What the walk of a value of the other side found in the block of that side
            Analyzer::Result otherBlock;
            // What the walk found in the block of the value's side
            Analyzer::Result block;
        };
        StartCondition startCondition;

        bool tracksValue() const {
            return valueMode != ValueMode::Watch;
        }

        Progress Break(Analyzer::Terminate t = Analyzer::Terminate::None) {
            if (stopMode != StopMode::Ignore && t != Analyzer::Terminate::None)
                terminate = t;
            return Progress::Break;
        }

        struct Branch {
            explicit Branch(Token* tok = nullptr) : endBlock(tok) {}
            // nullptr if there is nothing to walk, e.g. an if without else
            Token* endBlock = nullptr;
            Analyzer::Action action = Analyzer::Action::None;
            bool escape = false;
            bool escapeUnknown = false;
            // The path that walked the block is at its end
            bool reachesEnd = true;
            // The traversal that walked the block
            ForwardTraversal* traversal = nullptr;
            // The condition that holds on it, if it is a fork
            const Token* condTok = nullptr;
            // The paths that stopped in the block, if it was walked on a fork
            Outcome stoppedPaths;
            bool isEscape() const {
                return escape || escapeUnknown;
            }
            bool isConclusiveEscape() const {
                return escape && !escapeUnknown;
            }
            bool isModified() const {
                return action.isModified() && !isConclusiveEscape();
            }
            bool isInconclusive() const {
                return action.isInconclusive() && !isConclusiveEscape();
            }
            bool isDead() const {
                return action.isModified() || action.isInconclusive() || isEscape();
            }
            bool hasGoto() const {
                return endBlock ? ForwardTraversal::hasGoto(endBlock) : false;
            }
        };

        // A path that keeps the value up to date gives it up
        bool stopUpdates() {
            if (tracksValue()) {
                valueMode = ValueMode::Watch;
                stopMode = StopMode::Ignore;
            }
            return actions.isModified();
        }

        bool stopOnCondition(const Token* condTok) const
        {
            if (analyzer->isConditional() && findAstNode(condTok, [](const Token* tok) {
                return tok->isIncompleteVar();
            }))
                return true;
            return analyzer->stopOnCondition(condTok);
        }

        std::pair<bool, bool> evalCond(const Token* tok, const Token* ctx = nullptr) const {
            if (!tok)
                return std::make_pair(false, false);
            // Where the walk starts, the condition has the outcome that its value holds for
            if (!ctx && tok == startCondition.condTok)
                return std::make_pair(startCondition.then, !startCondition.then);
            std::vector<MathLib::bigint> result = analyzer->evaluate(tok, ctx);
            // TODO: We should convert to bool
            const bool checkThen = std::any_of(result.cbegin(), result.cend(), [](MathLib::bigint x) {
                return x != 0;
            });
            const bool checkElse = std::any_of(result.cbegin(), result.cend(), [](MathLib::bigint x) {
                return x == 0;
            });
            return std::make_pair(checkThen, checkElse);
        }

        bool isConditionTrue(const Token* tok, const Token* ctx = nullptr) const {
            return evalCond(tok, ctx).first;
        }

        bool isConditionFalse(const Token* tok, const Token* ctx = nullptr) const {
            const std::pair<bool, bool> check = evalCond(tok, ctx);
            return !check.first && check.second;
        }

        template<class T, class F, REQUIRES("T must be a Token class", std::is_convertible<T*, const Token*> )>
        Progress traverseTok(T* tok, const F &f, bool traverseUnknown, T** out = nullptr) {
            if (Token::Match(tok, "asm|goto"))
                return Break(Analyzer::Terminate::Bail);
            if (Token::Match(tok, "setjmp|longjmp (")) {
                // Traverse the parameters of the function before escaping
                traverseRecursive(tok->next()->astOperand2(), f, traverseUnknown);
                return Break(Analyzer::Terminate::Bail);
            }
            if (Token::simpleMatch(tok, "continue")) {
                if (loopEnds.empty())
                    return Break(Analyzer::Terminate::Escape);
                // If we are in a loop then jump to the end
                if (out)
                    *out = loopEnds.back();
            } else if (isEscapeKeyword(tok, settings)) {
                traverseRecursive(tok->astOperand2(), f, traverseUnknown);
                traverseRecursive(tok->astOperand1(), f, traverseUnknown);
                return Break(Analyzer::Terminate::Escape);
            } else if (Token::Match(tok, "%name% (") && isEscapeFunction(tok, settings().library)) {
                // Traverse the parameters of the function before escaping
                traverseRecursive(tok->next()->astOperand2(), f, traverseUnknown);
                return Break(Analyzer::Terminate::Escape);
            } else if (isUnevaluated(tok->previous())) {
                if (out)
                    *out = tok->link();
                return Progress::Skip;
            } else if (tok->astOperand1() && tok->astOperand2() && Token::Match(tok, "?|&&|%oror%")) {
                if (traverseConditional(tok, f, traverseUnknown) == Progress::Break)
                    return Break();
                if (out)
                    *out = nextAfterAstRightmostLeaf(tok);
                return Progress::Skip;
                // Skip lambdas
            } else if (T* lambdaEndToken = findLambdaEndToken(tok)) {
                if (checkScope(lambdaEndToken).isModified())
                    return Break(Analyzer::Terminate::Bail);
                if (out)
                    *out = lambdaEndToken->next();
                // Skip class scope
            } else if (tok->str() == "{" && tok->scope() && tok->scope()->isClassOrStruct()) {
                if (out)
                    *out = tok->link();
            } else {
                if (f(tok) == Progress::Break)
                    return Break();
            }
            return Progress::Continue;
        }

        template<class T, class F, REQUIRES("T must be a Token class", std::is_convertible<T*, const Token*> )>
        Progress traverseRecursive(T* tok, const F &f, bool traverseUnknown, unsigned int recursion=0) {
            if (!tok)
                return Progress::Continue;
            if (recursion > 10000)
                return Progress::Skip;
            T* firstOp = tok->astOperand1();
            T* secondOp = tok->astOperand2();
            // Evaluate:
            //     1. RHS of assignment before LHS
            //     2. Unary op before operand
            //     3. Function arguments before function call
            if (tok->isAssignmentOp() || !secondOp || isFunctionCall(tok))
                std::swap(firstOp, secondOp);
            if (firstOp && traverseRecursive(firstOp, f, traverseUnknown, recursion+1) == Progress::Break)
                return Break();
            const Progress p = tok->isAssignmentOp() ? Progress::Continue : traverseTok(tok, f, traverseUnknown);
            if (p == Progress::Break)
                return Break();
            if (p == Progress::Continue && secondOp && traverseRecursive(secondOp, f, traverseUnknown, recursion+1) == Progress::Break)
                return Break();
            if (tok->isAssignmentOp() && traverseTok(tok, f, traverseUnknown) == Progress::Break)
                return Break();
            return Progress::Continue;
        }

        template<class T, class F, REQUIRES("T must be a Token class", std::is_convertible<T*, const Token*> )>
        Progress traverseConditional(T* tok, F f, bool traverseUnknown) {
            Analyzer::Action action = analyzer->analyze(tok, Analyzer::Direction::Forward);
            if (action.isNone() && Token::Match(tok, "?|&&|%oror%") && tok->astOperand1() && tok->astOperand2()) {
                const T* condTok = tok->astOperand1();
                T* childTok = tok->astOperand2();
                bool checkThen, checkElse;
                std::tie(checkThen, checkElse) = evalCond(condTok);
                if (!checkThen && !checkElse) {
                    if (!traverseUnknown && stopOnCondition(condTok) && tok->str() != "?" && stopUpdates()) {
                        return Progress::Continue;
                    }
                    checkThen = true;
                    checkElse = true;
                }
                if (childTok->str() == ":") {
                    if (checkThen && traverseRecursive(childTok->astOperand1(), f, traverseUnknown) == Progress::Break)
                        return Break();
                    if (checkElse && traverseRecursive(childTok->astOperand2(), f, traverseUnknown) == Progress::Break)
                        return Break();
                } else {
                    if (!checkThen && tok->str() == "&&")
                        return Progress::Continue;
                    if (!checkElse && tok->str() == "||")
                        return Progress::Continue;
                    if (traverseRecursive(childTok, f, traverseUnknown) == Progress::Break)
                        return Break();
                }
            } else {
                return f(tok, action);
            }
            return Progress::Continue;
        }

        Progress update(Token* tok) {
            Analyzer::Action action = analyzer->analyze(tok, Analyzer::Direction::Forward);
            return update(tok, action);
        }

        Progress update(Token* tok, Analyzer::Action action)
        {
            actions |= action;
            if (!action.isNone() && tracksValue()) {
                Analyzer::Action a = action;
                if (valueMode == ValueMode::Track)
                    a.set(Analyzer::Action::Read, false);
                analyzer->update(tok, a, Analyzer::Direction::Forward);
            }
            if (action.isInconclusive() && !analyzer->lowerToInconclusive())
                return Break(Analyzer::Terminate::Inconclusive);
            if (action.isInvalid())
                return Break(Analyzer::Terminate::Modified);
            if (action.isWrite() && !action.isRead()) {
                if (stopMode != StopMode::Follow || action.isIncremental())
                    // Analysis of this write will continue separately
                    return Break(Analyzer::Terminate::Modified);
                valueMode = ValueMode::Track;
            }
            return Progress::Continue;
        }

        struct AsUpdate {
            ForwardTraversal* self = nullptr;

            explicit AsUpdate(ForwardTraversal* self) : self(self) {}

            template<class... Ts>
            Progress operator()(Ts... xs) const
            {
                assert(self);
                return self->update(xs ...);
            }
        };

        Progress updateTok(Token* tok, Token** out = nullptr) {
            return traverseTok(tok, AsUpdate{this}, false, out);
        }

        Progress updateRecursive(Token* tok) {
            return traverseRecursive(tok, AsUpdate{this}, false);
        }

        struct AsAnalyze {
            ForwardTraversal* self = nullptr;
            Analyzer::Action* result = nullptr;

            AsAnalyze(ForwardTraversal* self, Analyzer::Action* result) : self(self), result(result) {}

            Progress operator()(const Token* tok) const
            {
                assert(self);
                assert(result);
                return (*this)(tok, self->analyzer->analyze(tok, Analyzer::Direction::Forward));
            }

            Progress operator()(const Token* /*unused*/, Analyzer::Action action) const
            {
                assert(self);
                assert(result);
                *result = action;
                if (result->isModified() || result->isInconclusive())
                    return self->Break();
                return Progress::Continue;
            }
        };

        Analyzer::Action analyzeRecursive(const Token* start) {
            Analyzer::Action result = Analyzer::Action::None;
            traverseRecursive(start, AsAnalyze{this, &result}, true);
            return result;
        }

        Analyzer::Action analyzeRange(const Token* start, const Token* end) const {
            Analyzer::Action result = Analyzer::Action::None;
            for (const Token* tok = start; tok && tok != end; tok = tok->next()) {
                Analyzer::Action action = analyzer->analyze(tok, Analyzer::Direction::Forward);
                if (action.isModified() || action.isInconclusive())
                    return action;
                result |= action;
            }
            return result;
        }

        ForwardTraversal fork(bool analyze = false) const {
            ForwardTraversal ft = *this;
            if (analyze) {
                ft.valueMode = ValueMode::Watch;
                ft.stopMode = StopMode::Report;
            }
            ft.actions = Analyzer::Action::None;
            ft.parted = Outcome{};
            return ft;
        }

        // Another condition-fork may continue past its if: forkDepth bounds nesting, forkBudget the
        // total. <0 = off.
        bool canFork() const {
            assert(forkBudget != nullptr);
            const int depthLimit = settings().vfOptions.maxForwardConditionForkDepth;
            const int budgetLimit = settings().vfOptions.maxForwardConditionForks;
            return (depthLimit < 0 || forkDepth < depthLimit) && (budgetLimit < 0 || *forkBudget < budgetLimit);
        }

        // A value changed in one of the branches is only possible past them, on every path. False
        // if it cannot be lowered.
        static bool lowerAfterBranches(Analyzer& a, const std::vector<Branch>& branches) {
            if (std::any_of(branches.cbegin(), branches.cend(), std::mem_fn(&Branch::isModified)) && !a.lowerToPossible())
                return false;
            if (std::any_of(branches.cbegin(), branches.cend(), std::mem_fn(&Branch::isInconclusive)) &&
                !a.lowerToInconclusive())
                return false;
            return true;
        }

        std::vector<ForwardTraversal> tryForkScope(Token* endBlock, bool isModified = false) const {
            if (analyzer->updateScope(endBlock, isModified)) {
                ForwardTraversal ft = fork();
                return {std::move(ft)};
            }
            return std::vector<ForwardTraversal> {};
        }

        std::vector<ForwardTraversal> tryForkUpdateScope(Token* endBlock, bool isModified = false) const {
            std::vector<ForwardTraversal> result = tryForkScope(endBlock, isModified);
            for (ForwardTraversal& ft : result)
                ft.updateAllScopePaths(endBlock);
            return result;
        }

        static bool hasGoto(const Token* endBlock) {
            return Token::findsimplematch(endBlock->link(), "goto", endBlock);
        }

        static bool hasJump(const Token* endBlock) {
            return Token::findmatch(endBlock->link(), "goto|break", endBlock);
        }

        bool isEscapeScope(const Token* endBlock, bool& unknown) const {
            const Token* ftok = nullptr;
            const bool r = isReturnScope(endBlock, settings().library, &ftok);
            if (!r && ftok)
                unknown = true;
            return r;
        }

        Analyzer::Action analyzeScope(const Token* endBlock) const {
            return analyzeRange(endBlock->link(), endBlock);
        }

        Analyzer::Action checkScope(Token* endBlock) const {
            Analyzer::Action a = analyzeScope(endBlock);
            tryForkUpdateScope(endBlock, a.isModified());
            return a;
        }

        Analyzer::Action checkScope(const Token* endBlock) const {
            Analyzer::Action a = analyzeScope(endBlock);
            return a;
        }

        // What became of this path and of the paths that parted from it
        Outcome outcome(Progress p) const
        {
            Outcome paths = parted;
            if (p == Progress::Break)
                paths.stop(actions, terminate);
            else
                paths.reach(actions);
            return paths;
        }

        // Walk a block on this traversal. The paths do not part for good inside it: each one would
        // have to be followed past the block to the end of the range, which costs too much.
        Branch updateBranch(Token* endBlock, int depth)
        {
            const Analyzer::Action outerActions = actions;
            actions = Analyzer::Action::None;
            Outcome outer = std::move(parted);
            parted = Outcome{};
            const Progress p = updateRange(endBlock->link(), endBlock, false, depth);
            const Outcome paths = outcome(p);
            outer.add(parted, false);
            parted = std::move(outer);
            actions |= outerActions;

            Branch branch{endBlock};
            branch.action = paths.action;
            branch.reachesEnd = paths.reached;
            if (paths.allEscape()) {
                branch.escape = true;
                // The paths can miss a way through the block: a call is taken to return what an
                // earlier call of the same function returned. Unless the block structurally always
                // escapes, it may fall through and change the value on the way.
                bool structuralUnknown = false;
                const bool structuralEscape = isEscapeScope(endBlock, structuralUnknown);
                branch.escapeUnknown = !structuralEscape || structuralUnknown;
                if (branch.escapeUnknown)
                    branch.action |= analyzeScope(endBlock);
            } else {
                // Detect an escape the paths did not flag (e.g. an unknown noreturn call);
                // escapeUnknown reports a possible (unknown) escape.
                branch.escape = isEscapeScope(endBlock, branch.escapeUnknown);
                if (paths.unwalked())
                    branch.action |= analyzeScope(endBlock);
            }
            return branch;
        }

        // The condition was evaluated: walk the one block of the if that it selects
        Progress updateSingleIfBranch(Token* endBlock, const Token* skippedBlock, const Token* condTok, int depth)
        {
            // The walk starts at this if, and the value holds on the selected side only
            const bool atStart = condTok == startCondition.condTok;
            // The condition is only "known" because of an earlier assumption, so the
            // skipped block could still modify the value -> lower to possible
            if (!atStart && !condTok->hasKnownIntValue() && skippedBlock && analyzeScope(skippedBlock).isModified() &&
                !analyzer->lowerToPossible())
                return Break(Analyzer::Terminate::Bail);
            if (!endBlock) {
                // Record the state past the skipped block, so that the conditions evaluated later do
                // not each look for changes in it
                if (skippedBlock->next())
                    analyzer->updateState(skippedBlock->next());
                return atStart ? leaveStartCondition(skippedBlock) : Progress::Continue;
            }
            updateScopeState(endBlock);
            const Branch branch = updateBranch(endBlock, depth - 1);
            if (atStart) {
                // For the values of the other side, a block that ends with the condition having
                // their outcome is like a block that does not get to the code after it
                const bool agrees = branch.reachesEnd && agreesWithOtherSide(endBlock);
                startCondition.block = agrees ? Analyzer::Result{Analyzer::Action::None, Analyzer::Terminate::Escape}
                                               : blockResult(endBlock, branch.reachesEnd);
            }
            if (!branch.reachesEnd)
                return Progress::Break;
            // The branch was entered because of the tracked value; if it might not
            // return (it ends in a call to an unknown, possibly noreturn function)
            // then the value might not flow past the branch.
            if (!condTok->hasKnownIntValue() && !branch.escape && branch.escapeUnknown && !analyzer->lowerToInconclusive())
                return Break(Analyzer::Terminate::Bail);
            return atStart ? leaveStartCondition(skippedBlock) : Progress::Continue;
        }

        // A path that parted from this one stops
        void stopFork(ForwardTraversal& ft, Analyzer::Terminate t = Analyzer::Terminate::None)
        {
            ft.Break(t);
            parted.stop(ft.actions, ft.terminate);
        }

        // This path stopped; the path of a fork goes on in its place
        void replaceWith(ForwardTraversal ft)
        {
            Outcome paths = std::move(parted);
            paths.stop(actions, terminate);
            *this = std::move(ft);
            parted = std::move(paths);
        }

        // Walk a block on a fork of this traversal, on which the condition holds
        Branch updateForkedBranch(ForwardTraversal& ft, const Token* condTok, Token* endBlock, bool split, int depth) const
        {
            ft.actions = actions;
            if (split) {
                ++(*forkBudget);
                ++ft.forkDepth;
            }
            ft.analyzer->assume(condTok, true, Analyzer::Assume::Pending);
            Branch branch = ft.updateBranch(endBlock, depth);
            branch.traversal = &ft;
            branch.condTok = condTok;
            // The branch limit counts the branches on the way past the block, as it does for this path
            ft.branchCount = branchCount;
            // A fork that does not split uses up the fork limit as well. Otherwise the whole limit is
            // left for the forks that walk to the end of the range, which are the expensive ones.
            if (!split && branch.reachesEnd && canFork())
                ++(*forkBudget);
            branch.stoppedPaths = std::move(ft.parted);
            ft.parted = Outcome{};
            if (!branch.reachesEnd)
                branch.stoppedPaths.stop(ft.actions, ft.terminate);
            return branch;
        }

        // Neither outcome of the condition is known: the then block is walked on a fork, the else
        // block on this traversal.
        Progress updateIfBranches(const Token* condTok, Token* thenEnd, Token* elseEnd, const Token* end, bool conditional, bool split, int depth)
        {
            Token* ifEnd = elseEnd ? elseEnd : thenEnd;
            // The value only flows into the then block when the condition can split it; for an opaque
            // or correlated condition (e.g. 'if (f(x))') it does not, so the fork is analyze-only: the
            // block's effect is still tracked but nothing is reported in it.
            ForwardTraversal ft = fork(!analyzer->updateScope(thenEnd, false));
            const Branch thenBranch = updateForkedBranch(ft, condTok, thenEnd, split, depth - 1);

            // The condition is an assumption on this path if the then path drops the value. If the
            // then path goes on past the if, the value is the same with and without it. Otherwise
            // this path stands for the then path as well and records that the condition is false
            // only if that holds on both (e.g. 'if (x > 5) x = 5;'). With an else block the state is
            // recorded after it.
            const unsigned int pending = elseEnd ? Analyzer::Assume::Pending : Analyzer::Assume::None;
            bool assumed = true;
            if (thenBranch.isDead())
                analyzer->assume(condTok, false, pending);
            else if (thenBranch.reachesEnd && (split || ft.isConditionFalse(condTok, thenEnd->previous())))
                analyzer->assume(condTok, false, Analyzer::Assume::Quiet | Analyzer::Assume::Absolute | pending);
            else
                assumed = false;
            Branch elseBranch;
            if (elseEnd) {
                if (!assumed)
                    updateScopeState(elseEnd);
                elseBranch = updateBranch(elseEnd, depth - 1);
                if (elseBranch.reachesEnd)
                    analyzer->updateState(elseEnd->previous());
            } else if (!assumed && ifEnd->next()) {
                // An assumption records the state where the path goes on. Without one the state stays
                // at an earlier token, and every condition evaluated later looks for changes from there.
                analyzer->updateState(ifEnd->next());
            }
            elseBranch.traversal = this;
            return continueAfterBranches({thenBranch, elseBranch}, conditional, ifEnd->next(), end, split, depth);
        }

        // The blocks of a branching statement were walked, each on a fork or on this traversal.
        // Decide which of the paths go on past the statement. split: every path goes on to the end
        // of the range on its own. Otherwise one path goes on for all of them.
        Progress continueAfterBranches(const std::vector<Branch>& branches, bool conditional, Token* next, const Token* end, bool split, int depth)
        {
            const Analyzer::Action action =
                std::accumulate(branches.cbegin(), branches.cend(), Analyzer::Action{}, [](Analyzer::Action a, const Branch& branch) {
                return a | branch.action;
            });
            // The block of a fork is not on this path
            for (const Branch& branch : branches) {
                if (branch.traversal != this)
                    parted.action |= branch.action;
                else
                    actions |= branch.action;
            }
            const bool jumps = std::any_of(branches.cbegin(), branches.cend(), std::mem_fn(&Branch::hasGoto));
            const bool reachesEnd = std::all_of(branches.cbegin(), branches.cend(), [this](const Branch& branch) {
                return branch.traversal != this || branch.reachesEnd;
            });
            Progress progress = reachesEnd ? Progress::Continue : Progress::Break;
            if (reachesEnd) {
                if (std::any_of(branches.cbegin(), branches.cend(), std::mem_fn(&Branch::isDead)) && conditional &&
                    (stopUpdates() || action.isModified()))
                    progress = Break(Analyzer::Terminate::Conditional);
                else if (!lowerAfterBranches(*analyzer, branches) || jumps)
                    progress = Break(Analyzer::Terminate::Bail);
            }
            const bool stopped = progress == Progress::Break;
            std::vector<ForwardTraversal*> successors;
            for (const Branch& branch : branches) {
                if (branch.traversal == this || !branch.reachesEnd)
                    continue;
                ForwardTraversal& ft = *branch.traversal;
                ft.actions |= action;
                // With a split every fork goes on. Without one this path goes on for the forks,
                // unless it stopped or has given the value up and the fork keeps it up to date:
                // then the fork goes on in its place.
                const bool goesOn = split || stopped || (!tracksValue() && ft.tracksValue());
                if (jumps) {
                    stopFork(ft, Analyzer::Terminate::Bail);
                } else if (branch.isEscape()) {
                    stopFork(ft, Analyzer::Terminate::Escape);
                } else if (goesOn && !lowerAfterBranches(*ft.analyzer, branches)) {
                    stopFork(ft);
                } else if (goesOn) {
                    // Anchor the state (and the block's assignments) at the block end
                    ft.analyzer->assume(branch.condTok, true, Analyzer::Assume::Quiet | Analyzer::Assume::Absolute);
                    if (split)
                        parted.join(ft.updatePaths(next, end, depth - 1));
                    else
                        successors.push_back(&ft);
                }
            }
            // Each fork holds its own condition, so one of several cannot go on for the others
            const bool replaced = successors.size() == 1;
            // A path that stopped in a block is covered only if a path goes on for it past the
            // statement. Otherwise nothing walks the code that follows on its way.
            const bool covered = !split && (replaced || !stopped);
            for (const Branch& branch : branches)
                parted.add(branch.stoppedPaths, covered);
            if (replaced) {
                replaceWith(std::move(*successors.front()));
                return Progress::Continue;
            }
            for (ForwardTraversal* ft : successors)
                stopFork(*ft, Analyzer::Terminate::Bail);
            return progress;
        }

        bool reentersLoop(Token* endBlock, const Token* condTok, const Token* stepTok) const {
            if (!condTok)
                return true;
            if (Token::simpleMatch(condTok, ":"))
                return true;
            bool stepChangesCond = false;
            if (stepTok) {
                std::pair<const Token*, const Token*> exprToks = stepTok->findExpressionStartEndTokens();
                if (exprToks.first != nullptr && exprToks.second != nullptr)
                    stepChangesCond |=
                        findExpressionChanged(condTok, exprToks.first, exprToks.second->next(), settings) != nullptr;
            }
            const bool bodyChangesCond = findExpressionChanged(condTok, endBlock->link(), endBlock, settings);
            // Check for mutation in the condition
            const bool condChanged =
                nullptr != findAstNode(condTok, [&](const Token* tok) {
                return isVariableChanged(tok, 0, settings);
            });
            const bool changed = stepChangesCond || bodyChangesCond || condChanged;
            if (!changed)
                return true;
            ForwardTraversal ft = fork(true);
            ft.updateScope(endBlock);
            return ft.isConditionTrue(condTok) && bodyChangesCond;
        }

        Progress updateInnerLoop(Token* endBlock, Token* stepTok, Token* condTok) {
            loopEnds.push_back(endBlock);
            OnExit oe{[&] {
                    loopEnds.pop_back();
                }};
            if (endBlock && updateScope(endBlock) == Progress::Break)
                return Break();
            if (stepTok && updateRecursive(stepTok) == Progress::Break)
                return Break();
            if (condTok && !Token::simpleMatch(condTok, ":") && updateRecursive(condTok) == Progress::Break)
                return Break();
            return Progress::Continue;
        }

        Progress updateLoop(const Token* endToken,
                            Token* endBlock,
                            Token* condTok,
                            Token* initTok = nullptr,
                            Token* stepTok = nullptr,
                            bool exit = false) {
            if (initTok && updateRecursive(initTok) == Progress::Break)
                return Break();
            const bool isDoWhile = precedes(endBlock, condTok);
            bool checkThen = true;
            bool checkElse = false;
            if (condTok && !Token::simpleMatch(condTok, ":"))
                std::tie(checkThen, checkElse) = evalCond(condTok, isDoWhile ? endBlock->previous() : nullptr);
            // exiting a do while(false)
            if (checkElse && exit) {
                if (hasJump(endBlock)) {
                    if (!analyzer->lowerToPossible())
                        return Break(Analyzer::Terminate::Bail);
                    if (analyzer->isConditional() && stopUpdates())
                        return Break(Analyzer::Terminate::Conditional);
                }
                return Progress::Continue;
            }
            Analyzer::Action bodyAnalysis = analyzeScope(endBlock);
            Analyzer::Action allAnalysis = bodyAnalysis;
            Analyzer::Action condAnalysis;
            if (condTok) {
                condAnalysis = analyzeRecursive(condTok);
                allAnalysis |= condAnalysis;
            }
            if (stepTok)
                allAnalysis |= analyzeRecursive(stepTok);
            actions |= allAnalysis;
            // do while(false) is not really a loop
            if (checkElse && isDoWhile &&
                (condTok->hasKnownIntValue() ||
                 (!bodyAnalysis.isModified() && !condAnalysis.isModified() && condAnalysis.isRead()))) {
                if (updateScope(endBlock) == Progress::Break)
                    return Break();
                return updateRecursive(condTok);
            }
            if (allAnalysis.isInconclusive()) {
                if (!analyzer->lowerToInconclusive())
                    return Break(Analyzer::Terminate::Bail);
            } else if (allAnalysis.isModified() || (exit && allAnalysis.isIdempotent())) {
                if (!analyzer->lowerToPossible())
                    return Break(Analyzer::Terminate::Bail);
            }

            if (condTok && !Token::simpleMatch(condTok, ":")) {
                if (!isDoWhile || (!bodyAnalysis.isModified() && !bodyAnalysis.isIdempotent()))
                    if (updateRecursive(condTok) == Progress::Break)
                        return Break();
            }
            if (!checkThen && !checkElse && !isDoWhile && stopOnCondition(condTok) && stopUpdates())
                return Break(Analyzer::Terminate::Conditional);
            // condition is false, we don't enter the loop
            if (checkElse && !isDoWhile)
                return Progress::Continue;
            if (checkThen || isDoWhile) {
                // Since we are re-entering the loop then assume the condition is true to update the state
                if (exit)
                    analyzer->assume(condTok, true, Analyzer::Assume::Quiet | Analyzer::Assume::Absolute);
                if (updateInnerLoop(endBlock, stepTok, condTok) == Progress::Break)
                    return Break();
                // If loop re-enters then it could be modified again
                if (allAnalysis.isModified() && reentersLoop(endBlock, condTok, stepTok))
                    return Break(Analyzer::Terminate::Bail);
                if (allAnalysis.isIncremental())
                    return Break(Analyzer::Terminate::Bail);
            } else if (allAnalysis.isModified()) {
                std::vector<ForwardTraversal> ftv = tryForkScope(endBlock, allAnalysis.isModified());
                bool forkContinue = true;
                for (ForwardTraversal& ft : ftv) {
                    if (condTok)
                        ft.analyzer->assume(condTok, false, Analyzer::Assume::Quiet);
                    if (ft.updateInnerLoop(endBlock, stepTok, condTok) == Progress::Break)
                        forkContinue = false;
                }

                // TODO: Don't bail on missing condition
                if (!condTok)
                    return Break(Analyzer::Terminate::Bail);
                if (analyzer->isConditional() && stopUpdates())
                    return Break(Analyzer::Terminate::Conditional);
                analyzer->assume(condTok, false);
                if (forkContinue) {
                    for (ForwardTraversal& ft : ftv) {
                        if (!ft.actions.isIncremental())
                            ft.updateAllPaths(endBlock, endToken);
                    }
                }
                if (allAnalysis.isIncremental())
                    return Break(Analyzer::Terminate::Bail);
            } else {
                if (updateInnerLoop(endBlock, stepTok, condTok) == Progress::Break)
                    return Progress::Break;
                if (allAnalysis.isIncremental())
                    return Break(Analyzer::Terminate::Bail);
            }
            return Progress::Continue;
        }

        Progress updateLoopExit(const Token* endToken,
                                Token* endBlock,
                                Token* condTok,
                                Token* initTok = nullptr,
                                Token* stepTok = nullptr) {
            return updateLoop(endToken, endBlock, condTok, initTok, stepTok, true);
        }

        void updateScopeState(const Token* endBlock)
        {
            assert(endBlock->link());
            const Token* ctx = endBlock->link()->previous();
            if (Token::simpleMatch(ctx, ")"))
                ctx = ctx->link()->previous();
            if (ctx)
                analyzer->updateState(ctx);
        }

        Progress updateScope(Token* endBlock, int depth = 20)
        {
            if (!endBlock)
                return Break();
            updateScopeState(endBlock);
            return updateRange(endBlock->link(), endBlock, false, depth);
        }

        Analyzer::Result updateAllScopePaths(Token* endBlock, int depth = 20)
        {
            if (!endBlock)
                return Analyzer::Result{};
            updateScopeState(endBlock);
            return updateAllPaths(endBlock->link(), endBlock, depth);
        }

        // Walk this path and every path that parts from it to the end of the range
        Outcome updatePaths(Token* start, const Token* end, int depth)
        {
            return outcome(updateRange(start, end, true, depth));
        }

        // As updatePaths(), with the joint result of the paths
        Analyzer::Result updateAllPaths(Token* start, const Token* end, int depth = 20) {
            return jointResult(updatePaths(start, end, depth), end);
        }

        // The path leaves the statement that the walk started at. Its value holds on every path
        // after the statement only when the other side does not get there and no path that parted
        // from this one changed the value or was lost.
        Progress leaveStartCondition(const Token* otherEnd)
        {
            // The assignment that the walk followed is analyzed separately
            if (valueMode == ValueMode::Track)
                return Break(Analyzer::Terminate::Modified);
            const BlockEffect other = otherEnd ? otherBlockEffect(otherEnd) : BlockEffect::Lowers;
            if (other == BlockEffect::Drops)
                return Break(Analyzer::Terminate::Bail);
            const bool onlyPath = other == BlockEffect::Keeps && !actions.isModified() && !parted.action.isModified() &&
                                  parted.onlyEscapes();
            if (!onlyPath && !analyzer->lowerToPossible())
                return Break(Analyzer::Terminate::Bail);
            if (stopMode == StopMode::Follow) {
                stopMode = StopMode::Report;
            } else if (stopMode == StopMode::Ignore && !actions.isModified()) {
                // A path that gave the value up at a condition in the block writes it again after the block
                valueMode = ValueMode::Write;
                stopMode = StopMode::Report;
            }
            return Progress::Continue;
        }

        static Token* elseBlockEnd(Token* thenEnd) {
            return Token::simpleMatch(thenEnd, "} else {") ? thenEnd->linkAt(2) : nullptr;
        }

        // What the walk found in the block that it just walked on this traversal
        Analyzer::Result blockResult(const Token* blockEnd, bool reachesEnd) const {
            return jointResult(outcome(reachesEnd ? Progress::Continue : Progress::Break), blockEnd);
        }

        // At the end of the block of the value's side, the start condition has the outcome that it
        // has on the path around the block
        bool agreesWithOtherSide(const Token* blockEnd) const
        {
            if (!analyzer->isKnown() || !parted.onlyEscapes())
                return false;
            const std::pair<bool, bool> check = evalCond(startCondition.condTok, blockEnd->previous());
            return check.first != check.second && check.first != startCondition.then;
        }

        // What the block of the other side of the start condition does to the value after the statement
        enum class BlockEffect : std::uint8_t {
            // Paths through the block get to the code after the statement: the value is possible there
            Lowers,
            // No path through the block gets there with another value: the value holds as it is
            Keeps,
            // The block changes the value in a way that is not followed: nothing is known there
            Drops
        };

        BlockEffect otherBlockEffect(const Token* blockEnd) const
        {
            const Token* tok = startCondition.condTok->astTop()->previous();
            const Analyzer::Result& r = startCondition.otherBlock;
            const bool escapes = r.terminate == Analyzer::Terminate::Escape;
            const bool changes = !escapes && r.action.isModified();
            if (!Token::simpleMatch(tok, "if")) {
                // The loop is left where its condition is false, whatever the body does, unless
                // a jump leaves it
                const bool jumps = hasJump(blockEnd);
                const bool bails = !escapes && r.terminate != Analyzer::Terminate::None && r.terminate != Analyzer::Terminate::Modified;
                if ((bails && jumps) || (changes && tok->str() == "for"))
                    return BlockEffect::Drops;
                return jumps ? BlockEffect::Lowers : BlockEffect::Keeps;
            }
            if (escapes)
                return BlockEffect::Keeps;
            // The walk decides for a block that changes the value
            if (changes || r.terminate != Analyzer::Terminate::None)
                return BlockEffect::Drops;
            return isReturnScope(blockEnd, settings().library) ? BlockEffect::Keeps : BlockEffect::Lowers;
        }

        // The walk is going to start at an if or a loop with a value that holds on one side of its
        // condition only: in the block that is entered when the condition is true, or on the path
        // that does not enter it. otherBlock: what the walk of a value of the other side found in
        // the block of that side.
        void markCondition(const Token* condTok, bool then, const Analyzer::Result& otherBlock)
        {
            startCondition.condTok = condTok;
            startCondition.then = then;
            startCondition.otherBlock = otherBlock;
            // Until the value leaves the statement, an assignment is followed for what holds at the
            // end of the block
            stopMode = StopMode::Follow;
        }

        // The walk starts at this loop: the value holds in its body, or where the loop is left
        Progress updateStartLoop(Token* endBlock, int depth)
        {
            if (!startCondition.then) {
                if (endBlock->next())
                    analyzer->updateState(endBlock->next());
                return leaveStartCondition(endBlock);
            }
            updateScopeState(endBlock);
            const Branch branch = updateBranch(endBlock, depth - 1);
            startCondition.block = blockResult(endBlock, branch.reachesEnd);
            // The value does not leave the loop at the end of its body
            return Break();
        }

        Analyzer::Result jointResult(const Outcome& paths, const Token* end) const {
            // A path that stopped without an escape was not followed to one, but the code can show
            // that there is no way to the end of the range
            const bool escapes = paths.allEscape() ||
                                 (!paths.reached && paths.hasEscape() && isReturnScope(end, settings().library));
            return Analyzer::Result{paths.action, escapes ? Analyzer::Terminate::Escape : paths.worst()};
        }

        /**
         * Walk this path from start to end.
         * @param split the paths may part for good at an undecided if: nothing goes on after the
         *        range on this traversal. Otherwise one path has to stand for all of them at its end.
         *        A path that writes no values stands for all of them as well: each path that parts
         *        from it would be walked to the end of the range for the result alone.
         * @throws InternalError thrown on cyclic analysis
         */
        Progress updateRange(Token* start, const Token* end, bool split, int depth = 20) {
            if (depth < 0)
                return Break(Analyzer::Terminate::Bail);
            std::size_t i = 0;
            for (Token* tok = start; precedes(tok, end); tok = tok->next()) {
                Token* next = nullptr;
                if (tok->index() <= i)
                    throw InternalError(tok, "Cyclic forward analysis.");
                i = tok->index();

                if (tok->link()) {
                    // Skip casts..
                    if (tok->str() == "(" && !tok->astOperand2() && tok->isCast()) {
                        tok = tok->link();
                        continue;
                    }
                    // Skip template arguments..
                    if (tok->str() == "<") {
                        tok = tok->link();
                        continue;
                    }
                }

                // Evaluate RHS of assignment before LHS
                if (Token* assignTok = assignExpr(tok)) {
                    if (updateRecursive(assignTok) == Progress::Break)
                        return Break();
                    tok = nextAfterAstRightmostLeaf(assignTok);
                    if (!tok)
                        return Break();
                } else if (Token::simpleMatch(tok, ") {") && Token::Match(tok->link()->previous(), "for|while (") &&
                           !Token::simpleMatch(tok->link()->astOperand2(), ":")) {
                    // In the middle of a loop structure so bail
                    return Break(Analyzer::Terminate::Bail);
                } else if (tok->str() == ";" && tok->astParent()) {
                    Token* top = tok->astTop();
                    if (Token::Match(top->previous(), "for|while (") && Token::simpleMatch(top->link(), ") {")) {
                        Token* endCond = top->link();
                        Token* endBlock = endCond->linkAt(1);
                        Token* condTok = getCondTok(top);
                        Token* stepTok = getStepTok(top);
                        // The semicolon should belong to the initTok otherwise something went wrong, so just bail
                        if (tok->astOperand2() != condTok && !Token::simpleMatch(tok->astOperand2(), ";"))
                            return Break(Analyzer::Terminate::Bail);
                        if (updateLoop(end, endBlock, condTok, nullptr, stepTok) == Progress::Break)
                            return Break();
                    }
                } else if (tok->str() == "break") {
                    const Token *scopeEndToken = findNextTokenFromBreak(tok);
                    if (!scopeEndToken)
                        return Break();
                    tok = skipTo(tok, scopeEndToken, end);
                    if (!precedes(tok, end))
                        return Break(Analyzer::Terminate::Escape);
                    if (!analyzer->lowerToPossible())
                        return Break(Analyzer::Terminate::Bail);
                    // TODO: Don't break, instead move to the outer scope
                    if (!tok)
                        return Break();
                } else if (!tok->variable() && (Token::Match(tok, "%name% :") || tok->str() == "case")) {
                    if (!analyzer->lowerToPossible())
                        return Break(Analyzer::Terminate::Bail);
                } else if (tok->link() && tok->str() == "}" && tok == tok->scope()->bodyEnd) { // might be an init list
                    const Scope* scope = tok->scope();
                    if (contains({ScopeType::eDo, ScopeType::eFor, ScopeType::eWhile, ScopeType::eIf, ScopeType::eElse, ScopeType::eSwitch}, scope->type)) {
                        const bool inElse = scope->type == ScopeType::eElse;
                        const bool inDoWhile = scope->type == ScopeType::eDo;
                        const bool inLoop = contains({ScopeType::eDo, ScopeType::eFor, ScopeType::eWhile}, scope->type);
                        const bool hasElse = Token::simpleMatch(tok, "} else {");
                        Token* condTok = getCondTokFromEnd(tok);
                        if (!condTok)
                            return Break();
                        // When the 'else' branch escapes (e.g. returns), control can only continue
                        // here via the 'then' branch, so the value established there is still
                        // definite - keep it known instead of lowering to possible.
                        bool elseEscape = false;
                        if (!inLoop && !inElse && hasElse) {
                            bool unknownEscape = false;
                            elseEscape = isEscapeScope(tok->linkAt(2), unknownEscape);
                        }
                        if (!condTok->hasKnownIntValue() || inLoop) {
                            if (!elseEscape && !analyzer->lowerToPossible())
                                return Break(Analyzer::Terminate::Bail);
                        } else if (condTok->getKnownIntValue() == inElse) {
                            return Break();
                        }
                        // Handle loop
                        if (inLoop) {
                            Token* stepTok = getStepTokFromEnd(tok);
                            bool checkThen, checkElse;
                            std::tie(checkThen, checkElse) = evalCond(condTok);
                            if (stepTok && !checkElse) {
                                if (updateRecursive(stepTok) == Progress::Break)
                                    return Break();
                                if (updateRecursive(condTok) == Progress::Break)
                                    return Break();
                                // Reevaluate condition
                                std::tie(checkThen, checkElse) = evalCond(condTok);
                            }
                            if (!checkElse) {
                                if (updateLoopExit(end, tok, condTok, nullptr, stepTok) == Progress::Break)
                                    return Break();
                            }
                        }
                        analyzer->assume(condTok, !inElse);
                        assert(!inDoWhile || Token::simpleMatch(tok, "} while ("));
                        if (hasElse || inDoWhile)
                            tok = tok->linkAt(2);
                    } else if (contains({ScopeType::eTry, ScopeType::eCatch}, scope->type)) {
                        if (!analyzer->lowerToPossible())
                            return Break(Analyzer::Terminate::Bail);
                    } else if (scope->type == ScopeType::eLambda) {
                        return Break();
                    }
                } else if (tok->isControlFlowKeyword() && Token::Match(tok, "if|while|for (") &&
                           Token::simpleMatch(tok->linkAt(1), ") {")) {
                    Token* condTok = getCondTok(tok);
                    // The value of a walk that starts here holds after the condition, on one side of
                    // it. The statement is where the value comes from, not a branch on its way.
                    const bool atStart = condTok && condTok == startCondition.condTok;
                    if (!atStart && (settings().vfOptions.maxForwardBranches > 0) && (++branchCount > settings().vfOptions.maxForwardBranches)) {
                        // TODO: should be logged on function-level instead of file-level
                        if (settings().severity.isEnabled(Severity::information)) {
                            reportError(Severity::information, "normalCheckLevelMaxBranches", "Limiting analysis of branches. Use --check-level=exhaustive to analyze all branches.");
                        }
                        return Break(Analyzer::Terminate::Bail);
                    }
                    Token* endCond = tok->linkAt(1);
                    Token* endBlock = endCond->linkAt(1);
                    Token* initTok = getInitTok(tok);
                    if (!atStart && initTok && updateRecursive(initTok) == Progress::Break)
                        return Break();
                    if (atStart && Token::Match(tok, "for|while (")) {
                        if (updateStartLoop(endBlock, depth) == Progress::Break)
                            return Break();
                        tok = endBlock;
                    } else if (Token::Match(tok, "for|while (")) {
                        // For-range loop
                        if (Token::simpleMatch(condTok, ":")) {
                            Token* conTok = condTok->astOperand2();
                            if (conTok && updateRecursive(conTok) == Progress::Break)
                                return Break();
                            bool isEmpty = false;
                            std::vector<MathLib::bigint> result =
                                analyzer->evaluate(Analyzer::Evaluate::ContainerEmpty, conTok);
                            if (result.empty())
                                analyzer->assume(conTok, false, Analyzer::Assume::ContainerEmpty);
                            else
                                isEmpty = result.front() != 0;
                            if (!isEmpty && updateLoop(end, endBlock, condTok) == Progress::Break)
                                return Break();
                        } else {
                            Token* stepTok = getStepTok(tok);
                            // Dont pass initTok since it was already evaluated
                            if (updateLoop(end, endBlock, condTok, nullptr, stepTok) == Progress::Break)
                                return Break();
                        }
                        tok = endBlock;
                    } else {
                        // Traverse condition
                        if (!atStart && updateRecursive(condTok) == Progress::Break)
                            return Break();
                        // Check if condition is true or false
                        bool checkThen, checkElse;
                        std::tie(checkThen, checkElse) = evalCond(condTok);
                        const bool conditional = !checkThen && !checkElse && stopOnCondition(condTok);
                        if (conditional && stopUpdates())
                            return Break(Analyzer::Terminate::Conditional);
                        Token* elseEnd = elseBlockEnd(endBlock);
                        tok = elseEnd ? elseEnd : endBlock;
                        if (checkThen) {
                            if (updateSingleIfBranch(endBlock, elseEnd, condTok, depth) == Progress::Break)
                                return Break();
                        } else if (checkElse) {
                            if (updateSingleIfBranch(elseEnd, endBlock, condTok, depth) == Progress::Break)
                                return Break();
                        } else if (updateIfBranches(condTok, endBlock, elseEnd, end, conditional, split && tracksValue() && canFork(), depth) == Progress::Break) {
                            return Break();
                        }
                    }
                } else if (Token::simpleMatch(tok, "try {")) {
                    Token* endBlock = tok->linkAt(1);
                    ForwardTraversal tryTraversal = fork();
                    const Analyzer::Result tryResult = tryTraversal.updateAllScopePaths(endBlock, depth - 1);
                    bool bail = tryResult.action.isModified();
                    if (bail) {
                        actions = tryResult.action;
                        terminate = tryResult.terminate;
                        return Break();
                    }

                    while (Token::simpleMatch(endBlock, "} catch (")) {
                        Token* endCatch = endBlock->linkAt(2);
                        if (!Token::simpleMatch(endCatch, ") {"))
                            return Break();
                        endBlock = endCatch->linkAt(1);
                        ForwardTraversal ft = fork();
                        const Analyzer::Result r = ft.updateAllScopePaths(endBlock, depth - 1);
                        bail |= r.terminate != Analyzer::Terminate::None || r.action.isModified();
                    }
                    if (bail)
                        return Break();
                    tok = endBlock;
                } else if (Token::simpleMatch(tok, "do {")) {
                    Token* endBlock = tok->linkAt(1);
                    Token* condTok = Token::simpleMatch(endBlock, "} while (") ? endBlock->tokAt(2)->astOperand2() : nullptr;
                    if (updateLoop(end, endBlock, condTok) == Progress::Break)
                        return Break();
                    if (condTok)
                        tok = endBlock->linkAt(2)->next();
                    else
                        tok = endBlock;
                } else if (Token::Match(tok, "assert|ASSERT (")) {
                    const Token* condTok = tok->next()->astOperand2();
                    bool checkThen, checkElse;
                    std::tie(checkThen, checkElse) = evalCond(condTok);
                    if (checkElse)
                        return Break();
                    if (!checkThen)
                        analyzer->assume(condTok, true, Analyzer::Assume::Quiet | Analyzer::Assume::Absolute);
                } else if (Token::simpleMatch(tok, "switch (")) {
                    if (updateRecursive(tok->next()->astOperand2()) == Progress::Break)
                        return Break();
                    actions |= Analyzer::Action::Write; // bailout for switch scope
                    return Break();
                } else if (Token* callTok = callExpr(tok)) {
                    // TODO: Dont traverse tokens a second time
                    if (start != callTok && tok != callTok && (tok->str() != "." || tok != callTok->astOperand1()) && updateRecursive(callTok->astOperand1()) == Progress::Break)
                        return Break();
                    // Since the call could be an unknown macro, traverse the tokens as a range instead of recursively
                    if (!Token::simpleMatch(callTok, "( )") &&
                        updateRange(callTok->next(), callTok->link(), false, depth - 1) == Progress::Break)
                        return Break();
                    if (updateTok(callTok) == Progress::Break)
                        return Break();
                    tok = callTok->link();
                    if (!tok)
                        return Break();
                } else {
                    if (updateTok(tok, &next) == Progress::Break)
                        return Break();
                    if (next) {
                        if (precedes(next, end))
                            tok = next->previous();
                        else
                            return Progress::Continue;
                    }
                }
                // Prevent infinite recursion
                if (tok->next() == start)
                    break;
            }
            return Progress::Continue;
        }

        void reportError(Severity severity, const std::string& id, const std::string& msg) const {
            ErrorMessage::FileLocation loc(tokenList().getSourceFilePath(), 0, 0);
            const ErrorMessage errmsg({std::move(loc)}, tokenList().getSourceFilePath(), severity, msg, id, Certainty::normal);
            errorLogger().reportErr(errmsg);
        }

        bool isFunctionCall(const Token* tok) const
        {
            if (!::isFunctionCall(tok, settings().library))
                return false;
            if (!tok->isBinaryOp())
                return false;
            if (Token::simpleMatch(tok->link(), ") {"))
                return false;
            return !isUnevaluated(tok->previous());
        }

        static Token* assignExpr(Token* tok) {
            while (tok->astParent() && astIsLHS(tok)) {
                if (tok->astParent()->isAssignmentOp())
                    return tok->astParent();
                tok = tok->astParent();
            }
            return nullptr;
        }

        Token* callExpr(Token* tok) const
        {
            while (tok->astParent() && astIsLHS(tok)) {
                if (!Token::Match(tok, "%name%|::|<|."))
                    break;
                if (Token::simpleMatch(tok, "<") && !tok->link())
                    break;
                tok = tok->astParent();
            }
            if (isFunctionCall(tok))
                return tok;
            return nullptr;
        }

        static Token* skipTo(Token* tok, const Token* dest, const Token* end = nullptr) {
            if (end && dest->index() > end->index())
                return nullptr;
            const int i = dest->index() - tok->index();
            if (i > 0)
                return tok->tokAt(dest->index() - tok->index());
            return nullptr;
        }

        static Token* getStepTokFromEnd(Token* tok) {
            if (!Token::simpleMatch(tok, "}"))
                return nullptr;
            Token* end = tok->link()->previous();
            if (!Token::simpleMatch(end, ")"))
                return nullptr;
            return getStepTok(end->link());
        }
    };
}

Analyzer::Result valueFlowGenericForward(Token* start, const Token* end, const ValuePtr<Analyzer>& a, const TokenList& tokenList, ErrorLogger& errorLogger, const Settings& settings)
{
    if (a->invalid())
        return Analyzer::Result{Analyzer::Action::None, Analyzer::Terminate::Bail};
    ForwardTraversal ft{a, tokenList, errorLogger, settings};
    if (start)
        ft.analyzer->updateState(start);
    return ft.updateAllPaths(start, end);
}

// How much the walk of a value shows of what the block of its side does: a known value the most,
// then an impossible one. A possible value does not hold on every path through the block.
static int certainty(const Analyzer& a)
{
    if (a.isKnown())
        return 2;
    return a.isImpossible() ? 1 : 0;
}

// Walk the values that hold for one outcome of a condition. Returns what the walk of the most
// certain value found in the block of that outcome.
static Analyzer::Result forwardConditionValues(Token* tok,
                                               const Token* end,
                                               std::vector<ValuePtr<Analyzer>> values,
                                               bool inThen,
                                               const Analyzer::Result& otherBlock,
                                               const TokenList& tokenList,
                                               ErrorLogger& errorLogger,
                                               const Settings& settings)
{
    const bool invalid = std::any_of(values.cbegin(), values.cend(), [](const ValuePtr<Analyzer>& a) {
        return a->invalid();
    });
    const int best = std::accumulate(values.cbegin(), values.cend(), 0, [](int best, const ValuePtr<Analyzer>& a) {
        return std::max(best, certainty(*a));
    });
    Analyzer::Result block;
    for (ValuePtr<Analyzer>& a : values) {
        if (a->invalid())
            continue;
        const bool shows = best > 0 && certainty(*a) == best;
        ForwardTraversal ft{std::move(a), tokenList, errorLogger, settings};
        ft.markCondition(getCondTok(tok), inThen, otherBlock);
        ft.updateAllPaths(tok, end);
        if (shows)
            block = ft.startCondition.block;
    }
    return invalid ? Analyzer::Result{Analyzer::Action::None, Analyzer::Terminate::Bail} : block;
}

std::array<Analyzer::Result, 2> valueFlowGenericForwardCondition(Token* condTok,
                                                                 const Token* end,
                                                                 std::vector<ValuePtr<Analyzer>> thenValues,
                                                                 std::vector<ValuePtr<Analyzer>> elseValues,
                                                                 const TokenList& tokenList,
                                                                 ErrorLogger& errorLogger,
                                                                 const Settings& settings)
{
    Token* tok = condTok->astTop()->previous();
    assert(Token::Match(tok, "if|while|for ("));
    // The then values are walked first: nothing has walked the else block for them
    const Analyzer::Result thenBlock =
        forwardConditionValues(tok, end, std::move(thenValues), true, Analyzer::Result{}, tokenList, errorLogger, settings);
    const Analyzer::Result elseBlock =
        forwardConditionValues(tok, end, std::move(elseValues), false, thenBlock, tokenList, errorLogger, settings);
    return {{thenBlock, elseBlock}};
}

Analyzer::Result valueFlowGenericForward(Token* start, const ValuePtr<Analyzer>& a, const TokenList& tokenList, ErrorLogger& errorLogger, const Settings& settings)
{
    if (Settings::terminated())
        throw TerminateException();
    if (a->invalid())
        return Analyzer::Result{Analyzer::Action::None, Analyzer::Terminate::Bail};
    ForwardTraversal ft{a, tokenList, errorLogger, settings};
    (void)ft.updateRecursive(start);
    return Analyzer::Result{ ft.actions, ft.terminate };
}
