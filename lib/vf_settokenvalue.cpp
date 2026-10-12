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

#include "vf_settokenvalue.h"

#include "astutils.h"
#include "calculate.h"
#include "config.h"
#include "infer.h"
#include "library.h"
#include "mathlib.h"
#include "platform.h"
#include "settings.h"
#include "symboldatabase.h"
#include "token.h"
#include "utils.h"
#include "valueflow.h"
#include "valueptr.h"
#include "vfvalue.h"

#include "vf_common.h"

#include <algorithm>
#include <climits>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <list>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace ValueFlow
{
    static Library::Container::Yield getContainerYield(Token* tok, const Library& library, Token*& parent)
    {
        if (Token::Match(tok, ". %name% (") && tok->astParent() == tok->tokAt(2) && tok->astOperand1() &&
            tok->astOperand1()->valueType()) {
            const Library::Container* c = getLibraryContainer(tok->astOperand1());
            parent = tok->astParent();
            return c ? c->getYield(tok->strAt(1)) : Library::Container::Yield::NO_YIELD;
        }
        if (Token::Match(tok->previous(), "%name% (")) {
            parent = tok;
            if (const Library::Function* f = library.getFunction(tok->previous())) {
                return f->containerYield;
            }
        }
        return Library::Container::Yield::NO_YIELD;
    }

    static const ValueType* getImplicitConversionType(Token* parent,
                                                      const Token* sourceTok,
                                                      const Settings& settings,
                                                      ValueType& commonType)
    {
        if (!parent)
            return nullptr;

        const Token* lhs = parent->astOperand1();
        const Token* rhs = parent->astOperand2();
        if (parent->str() == ":" && parent->astParent() && parent->astParent()->str() == "?")
            return parent->astParent()->valueType();
        if (parent->str() == "=")
            return nullptr;
        // '&&' and '||' apply the integer promotions to each operand, not the usual arithmetic
        // conversions, so there is no common type to truncate the operand value to.
        if (parent->tokType() == Token::eLogicalOp)
            return nullptr;
        if ((parent->isConstOp() || parent->isAssignmentOp()) && lhs && rhs && lhs->valueType() && rhs->valueType()) {
            if (Token::Match(parent, "<<|>>")) {
                const Token* operand = sourceTok == lhs ? lhs : rhs;
                commonType = ValueType::getCommonIntegralType(operand->valueType(), nullptr, settings);
            } else {
                commonType = ValueType::getCommonIntegralType(lhs->valueType(), rhs->valueType(), settings);
            }
            return &commonType;
        }
        return nullptr;
    }

    // Like castValue(), but resolves plain char via the shared platform-sign policy.
    // If the default sign is unknown, the value is kept only when both interpretations agree.
    static ConvertedValue castIntegralValue(Value value, const ValueType& type, int bits, const Settings& settings)
    {
        const ValueType::Sign sign = resolveCharSign(type, settings.platform);
        if (sign != ValueType::Sign::UNKNOWN_SIGN)
            return castValue(std::move(value), sign, bits);
        const char defaultSign = settings.platform.defaultSign;
        if (defaultSign == 's' || defaultSign == 'S')
            return castValue(std::move(value), ValueType::Sign::SIGNED, bits);
        if (defaultSign == 'u' || defaultSign == 'U')
            return castValue(std::move(value), ValueType::Sign::UNSIGNED, bits);
        ConvertedValue signedValue = castValue(value, ValueType::Sign::SIGNED, bits);
        const ConvertedValue unsignedValue = castValue(std::move(value), ValueType::Sign::UNSIGNED, bits);
        if (!signedValue.valid || !unsignedValue.valid ||
            signedValue.value.intvalue != unsignedValue.value.intvalue)
            return ConvertedValue{};
        return signedValue;
    }

    ConvertedValue truncateImplicitConversion(Token* parent, const Token* sourceTok, Value value, const Settings& settings)
    {
        if (!parent || (!value.isIntValue() &&
                        !(value.isSymbolicValue() && value.bound != Value::Bound::Point)))
            return ConvertedValue(std::move(value));

        ValueType commonType;
        const ValueType* const destination = getImplicitConversionType(parent, sourceTok, settings, commonType);

        if (!destination || !destination->isIntegral() || destination->pointer)
            return ConvertedValue(std::move(value));
        const ValueType* const source = sourceTok ? sourceTok->valueType() : nullptr;
        const ValueType::Sign sourceSign = source ? resolveCharSign(*source, settings.platform) :
                                           ValueType::Sign::UNKNOWN_SIGN;
        const ValueType::Sign destinationSign = resolveCharSign(*destination, settings.platform);
        if (source && source->isIntegral() && !source->pointer && source->type != ValueType::Type::BOOL &&
            destination->type != ValueType::Type::BOOL && sourceSign != ValueType::Sign::UNKNOWN_SIGN &&
            sourceSign == destinationSign)
            return ConvertedValue(std::move(value));

        if (value.isImpossible() && value.isIntValue() && value.bound == Value::Bound::Point) {
            if (!isValueRangePreservingConversion(source, destination, settings, value))
                return ConvertedValue{};
            if (sourceSign == ValueType::Sign::SIGNED && destinationSign == ValueType::Sign::UNSIGNED &&
                destination->type != ValueType::Type::BOOL) {
                const MathLib::bigint originalValue = value.intvalue;
                const int bits = static_cast<int>(ValueFlow::getTypeBits(*destination, settings));
                ConvertedValue converted = castIntegralValue(std::move(value), *destination, bits, settings);
                if (!converted.valid)
                    return ConvertedValue{};
                converted.value.wideintvalue = originalValue;
                return converted;
            }
            return ConvertedValue(std::move(value));
        }
        if (value.isIntValue() && value.bound != Value::Bound::Point)
            return convertValueRange(std::move(value), source, destination, settings, sourceTok, parent);
        if (value.isImpossible() || value.bound != Value::Bound::Point || value.isSymbolicValue())
            return isValueRangePreservingConversion(source, destination, settings, value) ?
                   ConvertedValue(std::move(value)) : ConvertedValue{};
        if (destination->type == ValueType::Type::BOOL) {
            value.intvalue = value.intvalue != 0;
            return ConvertedValue(std::move(value));
        }
        if (isValueRangePreservingConversion(source, destination, settings, value))
            return ConvertedValue(std::move(value));
        const int bits = static_cast<int>(ValueFlow::getTypeBits(*destination, settings));
        const MathLib::bigint originalValue = value.intvalue;
        ConvertedValue converted = castIntegralValue(std::move(value), *destination, bits, settings);
        if (!converted.valid)
            return ConvertedValue{};
        converted.value.wideintvalue = originalValue;
        return converted;
    }

    static const Token *getCastTypeStartToken(const Token *parent, const Library& library)
    {
        // TODO: This might be a generic utility function?
        if (!Token::Match(parent, "{|("))
            return nullptr;
        // Functional cast
        if (parent->isBinaryOp() && Token::Match(parent->astOperand1(), "%type% (|{") &&
            parent->astOperand1()->tokType() == Token::eType && astIsPrimitive(parent))
            return parent->astOperand1();
        if (parent->str() != "(")
            return nullptr;
        if (!parent->astOperand2() && Token::Match(parent, "( %name%|::")) {
            const Token* ftok = parent->next();
            if (ftok->isStandardType())
                return ftok;
            if (Token::simpleMatch(ftok, "::"))
                ftok = ftok->next();
            while (Token::Match(ftok, "%name% ::"))
                ftok = ftok->tokAt(2);
            if (library.isNotLibraryFunction(ftok))
                return parent->next();
        }
        if (parent->astOperand2() && Token::Match(parent->astOperand1(), "const_cast|dynamic_cast|reinterpret_cast|static_cast <"))
            return parent->astOperand1()->tokAt(2);
        return nullptr;
    }

    static bool isNumeric(const Value& value) {
        return value.isIntValue() || value.isFloatValue();
    }

    static void setTokenValueCast(Token* parent,
                                  const ValueType& valueType,
                                  const Token* sourceTok,
                                  Value value,
                                  const Settings& settings)
    {
        const ValueType* const sourceType = sourceTok ? sourceTok->valueType() : nullptr;
        if (valueType.type == ValueType::Type::BOOL && sourceType && sourceType->pointer > 0 &&
            value.isSymbolicValue() && value.isKnown() && value.bound == Value::Bound::Point && value.intvalue == 0) {
            setTokenValue(parent, std::move(value), settings);
            return;
        }
        if (valueType.pointer)
            setTokenValue(parent, std::move(value), settings);
        else if (valueType.isIntegral() && (isNumeric(value) || value.isSymbolicValue())) {
            if (value.isImpossible() || value.bound != Value::Bound::Point || value.isSymbolicValue()) {
                if (value.isFloatValue()) {
                    const int bits = static_cast<int>(ValueFlow::getTypeBits(valueType, settings));
                    ConvertedValue converted = castIntegralValue(std::move(value), valueType, bits, settings);
                    if (!converted.valid)
                        return;
                    value = std::move(converted.value);
                } else {
                    if (value.isIntValue() && value.bound != Value::Bound::Point) {
                        // Value flow visits the bounds of the source one by one, so the fact that proves a
                        // range may arrive after the fact that needs it. Once the facts together prove a
                        // range the destination represents exactly, keep all of them. A fact that is
                        // already recorded counts as recorded, whatever path introduced it first.
                        std::vector<Value> fitted;
                        if (sourceType && sourceType->isIntegral() && !sourceType->pointer)
                            fitted = getFittedSourceValues(sourceTok, value, parent, &valueType, settings);
                        if (!fitted.empty()) {
                            for (const Value& fact : fitted) {
                                const bool recorded = std::any_of(parent->values().cbegin(), parent->values().cend(),
                                                                  [&](const Value& existing) {
                                    return existing.valueType == fact.valueType && existing.bound == fact.bound &&
                                           existing.isImpossible() == fact.isImpossible() &&
                                           existing.intvalue == fact.intvalue && existing.tokvalue == fact.tokvalue;
                                });
                                if (!recorded)
                                    setTokenValue(parent, fact, settings);
                            }
                            setTokenValue(parent, std::move(value), settings);
                            return;
                        }
                        ConvertedValue converted = convertValueRange(std::move(value), sourceType, &valueType, settings,
                                                                     sourceTok, parent);
                        if (!converted.valid)
                            return;
                        value = std::move(converted.value);
                    } else if (!isValueRangePreservingConversion(sourceType, &valueType, settings, value)) {
                        return;
                    }
                    if (value.isImpossible() && value.isIntValue() && value.bound == Value::Bound::Point && sourceType &&
                        sourceType->sign == ValueType::Sign::SIGNED && valueType.sign == ValueType::Sign::UNSIGNED &&
                        valueType.type != ValueType::Type::BOOL) {
                        const int bits = static_cast<int>(ValueFlow::getTypeBits(valueType, settings));
                        ConvertedValue converted = castIntegralValue(std::move(value), valueType, bits, settings);
                        if (!converted.valid)
                            return;
                        value = std::move(converted.value);
                    }
                }
                setTokenValue(parent, std::move(value), settings);
                return;
            }
            if (valueType.type == ValueType::Type::BOOL) {
                value.intvalue = value.isFloatValue() ? std::fpclassify(value.floatValue) != FP_ZERO : value.intvalue != 0;
                value.valueType = Value::ValueType::INT;
            } else {
                const int bits = static_cast<int>(ValueFlow::getTypeBits(valueType, settings));
                if (bits == 0) {
                    if (!isValueRangePreservingConversion(sourceType, &valueType, settings, value))
                        return;
                } else {
                    ConvertedValue converted = castIntegralValue(std::move(value), valueType, bits, settings);
                    if (!converted.valid)
                        return;
                    value = std::move(converted.value);
                }
            }
            setTokenValue(parent, std::move(value), settings);
        } else if (valueType.isFloat() && isNumeric(value)) {
            if (value.isImpossible() || value.bound != Value::Bound::Point)
                return;
            if (value.isIntValue())
                value.floatValue = static_cast<double>(value.intvalue);
            value.valueType = Value::ValueType::FLOAT;
            setTokenValue(parent, std::move(value), settings);
        } else if (value.isIntValue()) {
            const long long charMax = settings.platform.signedCharMax();
            const long long charMin = settings.platform.signedCharMin();
            if (charMin <= value.intvalue && value.intvalue <= charMax) {
                // unknown type, but value is small so there should be no truncation etc
                setTokenValue(parent, std::move(value), settings);
            }
        }
    }

    // does the operation cause a loss of information?
    static bool isNonInvertibleOperation(const Token* tok)
    {
        return !Token::Match(tok, "+|-");
    }

    static bool isComputableValue(const Token* parent, const Value& value)
    {
        const bool noninvertible = isNonInvertibleOperation(parent);
        if (noninvertible && value.isImpossible())
            return false;
        if (!value.isIntValue() && !value.isFloatValue() && !value.isTokValue() && !value.isIteratorValue())
            return false;
        if (value.isIteratorValue() && !Token::Match(parent, "+|-"))
            return false;
        if (value.isTokValue() && (!parent->isComparisonOp() || !Token::Match(value.tokvalue, "{|%str%")))
            return false;
        return true;
    }

    /** Set token value for cast */
    static bool isCompatibleValueTypes(Value::ValueType x, Value::ValueType y)
    {
        static const std::unordered_map<Value::ValueType,
                                        std::unordered_set<Value::ValueType, EnumClassHash>,
                                        EnumClassHash>
        compatibleTypes = {
            {Value::ValueType::INT,
             {Value::ValueType::FLOAT,
              Value::ValueType::SYMBOLIC,
              Value::ValueType::TOK}},
            {Value::ValueType::FLOAT, {Value::ValueType::INT}},
            {Value::ValueType::TOK, {Value::ValueType::INT}},
            {Value::ValueType::ITERATOR_START, {Value::ValueType::INT}},
            {Value::ValueType::ITERATOR_END, {Value::ValueType::INT}},
        };
        if (x == y)
            return true;
        auto it = compatibleTypes.find(x);
        if (it == compatibleTypes.end())
            return false;
        return it->second.count(y) > 0;
    }

    static bool isCompatibleValues(const Value& value1, const Value& value2)
    {
        if (value1.isSymbolicValue() && value2.isSymbolicValue() && value1.tokvalue->exprId() != value2.tokvalue->exprId())
            return false;
        if (!isCompatibleValueTypes(value1.valueType, value2.valueType))
            return false;
        if (value1.isKnown() || value2.isKnown())
            return true;
        if (value1.isImpossible() || value2.isImpossible())
            return false;
        if (value1.varId == 0 || value2.varId == 0)
            return true;
        if (value1.varId == value2.varId && value1.varvalue == value2.varvalue && value1.isIntValue() && value2.isIntValue())
            return true;
        return false;
    }

    static bool isFunctionCall(const Token* tok, const Settings& settings)
    {
        if (!tok)
            return false;
        if (tok->str() == "{")
            return true;
        if (tok->str() == "(") {
            if (tok->astOperand1() && tok->astOperand1()->isControlFlowKeyword())
                return false;
            if (Token::Match(tok->next(), "%name%") && !settings.library.isNotLibraryFunction(tok->next()))
                return true;
            if (Token::Match(tok->previous(), "%name%|>"))
                return true;
            if (Token::Match(tok->astOperand1(), "%name%|(|[|*|."))
                return true;
        }
        return false;
    }

    /** set ValueFlow value and perform calculations if possible */
    class UnsignedWrapCheck {
    public:
        explicit UnsignedWrapCheck(const Token* parent)
            : mParent(parent), mUnsignedResult(isUnsignedArithmeticResult(parent)) {}

        bool mayWrap(const Settings& settings) {
            if (!mUnsignedResult)
                return false;
            if (!mChecked) {
                mMayWrap = !isUnsignedArithmeticNoWrap(mParent, settings, false);
                mChecked = true;
            }
            return mMayWrap;
        }

    private:
        const Token* mParent;
        bool mUnsignedResult;
        bool mChecked = false;
        bool mMayWrap = false;
    };

    static bool hasRangeBound(const Value& value)
    {
        return (value.isIntValue() || value.isSymbolicValue()) && value.bound != Value::Bound::Point;
    }

    // The values of an operand as the operation sees them, after the conversion to the common type.
    // Values whose converted value is not known are left out.
    struct OperandValues {
        std::list<Value> converted;
        std::vector<const Value*> values;
    };

    static OperandValues convertOperandValues(Token* parent, const Token* operand, const Settings& settings)
    {
        OperandValues result;
        for (const Value& storedValue : operand->values()) {
            if (!storedValue.isIntValue() && !storedValue.isSymbolicValue()) {
                result.values.push_back(&storedValue);
                continue;
            }
            ValueType commonType;
            const ValueType* const destination = getImplicitConversionType(parent, operand, settings, commonType);
            if (!destination || !destination->isIntegral() || destination->pointer ||
                isValueRangePreservingConversion(operand->valueType(), destination, settings, storedValue)) {
                result.values.push_back(&storedValue);
                continue;
            }
            ConvertedValue converted = truncateImplicitConversion(parent, operand, storedValue, settings);
            if (!converted.valid)
                continue;
            result.converted.push_back(std::move(converted.value));
            result.values.push_back(&result.converted.back());
        }
        return result;
    }

    static void setTokenValueBinaryOp(Token* parent,
                                      const Value& value1,
                                      const Value& value2,
                                      UnsignedWrapCheck& wrapCheck,
                                      const Settings& settings)
    {
        if (!isComputableValue(parent, value1) || !isComputableValue(parent, value2))
            return;
        if (value1.path != value2.path && value1.path != 0 && value2.path != 0)
            return;
        if (value1.isIteratorValue() && value2.isIteratorValue())
            return;
        if (!isCompatibleValues(value1, value2))
            return;
        if ((hasRangeBound(value1) || hasRangeBound(value2)) && wrapCheck.mayWrap(settings))
            return;
        Value result(0);
        combineValueProperties(value1, value2, result);
        if (astIsFloat(parent, false)) {
            if (!result.isIntValue() && !result.isFloatValue())
                return;
            result.valueType = Value::ValueType::FLOAT;
        }
        const bool isFloat = value1.isFloatValue() || value2.isFloatValue();
        if (isFloat && Token::Match(parent, "&|^|%|<<|>>|==|!=|%or%"))
            return;
        const auto intValue1 = [&]() -> MathLib::bigint {
            return value1.isFloatValue() ? static_cast<MathLib::bigint>(value1.floatValue) : value1.intvalue;
        };
        const auto intValue2 = [&]() -> MathLib::bigint {
            return value2.isFloatValue() ? static_cast<MathLib::bigint>(value2.floatValue) : value2.intvalue;
        };
        if (Token::Match(parent, "==|!=")) {
            if ((value1.isIntValue() && value2.isTokValue()) || (value1.isTokValue() && value2.isIntValue())) {
                if (parent->str() == "==")
                    result.intvalue = 0;
                else if (parent->str() == "!=")
                    result.intvalue = 1;
            } else if (value1.isIntValue() && value2.isIntValue()) {
                bool error = false;
                result.intvalue = calculate(parent->str(), intValue1(), intValue2(), &error);
                if (error)
                    return;
            } else if (value1.isTokValue() && value2.isTokValue() &&
                       (astIsContainer(parent->astOperand1()) || astIsContainer(parent->astOperand2()))) {
                const Token* tok1 = value1.tokvalue;
                const Token* tok2 = value2.tokvalue;
                bool equal = false;
                if (Token::Match(tok1, "%str%") && Token::Match(tok2, "%str%")) {
                    equal = tok1->str() == tok2->str();
                } else if (Token::simpleMatch(tok1, "{") && Token::simpleMatch(tok2, "{")) {
                    std::vector<const Token*> args1 = getArguments(tok1);
                    std::vector<const Token*> args2 = getArguments(tok2);
                    if (args1.size() == args2.size()) {
                        if (!std::all_of(args1.begin(), args1.end(), std::mem_fn(&Token::hasKnownIntValue)))
                            return;
                        if (!std::all_of(args2.begin(), args2.end(), std::mem_fn(&Token::hasKnownIntValue)))
                            return;
                        equal = std::equal(args1.begin(),
                                           args1.end(),
                                           args2.begin(),
                                           [&](const Token* atok, const Token* btok) {
                            return atok->getKnownIntValue() == btok->getKnownIntValue();
                        });
                    } else {
                        equal = false;
                    }
                } else {
                    return;
                }
                result.intvalue = parent->str() == "==" ? equal : !equal;
            } else {
                return;
            }
            setTokenValue(parent, std::move(result), settings);
        } else if (Token::Match(parent, "%op%")) {
            if (Token::Match(parent, "%comp%")) {
                if (!isFloat && !value1.isIntValue() && !value2.isIntValue())
                    return;
            } else if (value1.isTokValue() || value2.isTokValue()) {
                return;
            }
            bool error = false;
            if (isFloat) {
                const double floatValue1 = value1.isFloatValue() ? value1.floatValue : static_cast<double>(value1.intvalue);
                const double floatValue2 = value2.isFloatValue() ? value2.floatValue : static_cast<double>(value2.intvalue);
                auto val = calculate(parent->str(), floatValue1, floatValue2, &error);
                if (result.isFloatValue()) {
                    result.floatValue = val;
                } else {
                    result.intvalue = static_cast<MathLib::bigint>(val);
                }
            } else {
                auto val = calculate(parent->str(), intValue1(), intValue2(), &error);
                if (result.isFloatValue()) {
                    result.floatValue = static_cast<double>(val);
                } else {
                    result.intvalue = val;
                }
            }
            if (error)
                return;
            if (isUnsignedArithmeticResult(parent) && value1.bound == Value::Bound::Point &&
                value2.bound == Value::Bound::Point && result.isIntValue()) {
                const ValueType* const resultType = parent->valueType();
                const size_t resultSize = resultType->getSizeOf(settings,
                                                                ValueType::Accuracy::ExactOrZero,
                                                                ValueType::SizeOf::Pointer);
                if (resultSize > 0 && resultSize < sizeof(MathLib::bigint)) {
                    result.wideintvalue = result.intvalue;
                    result.intvalue = ValueFlow::truncateIntValue(result.intvalue,
                                                                  resultSize,
                                                                  resultType,
                                                                  settings.platform);
                }
            }
            // If the bound comes from the second value then invert the bound when subtracting
            if (Token::simpleMatch(parent, "-") && value2.bound == result.bound &&
                value2.bound != Value::Bound::Point)
                result.invertBound();
            setTokenValue(parent, std::move(result), settings);
        }
    }

    void setTokenValue(Token* tok,
                       Value value,
                       const Settings& settings,
                       SourceLocation loc)
    {
        // Skip setting values that are too big since its ambiguous
        if (!value.isImpossible() && value.isIntValue() && value.intvalue < 0 && astIsUnsigned(tok)
            && tok->valueType()->getSizeOf(settings, ValueType::Accuracy::LowerBound, ValueType::SizeOf::Pointer)
            >= sizeof(MathLib::bigint))
            return;
        // a container size value on a container expression belongs to that expression, while a
        // pointer or an iterator only transports the size of the container it was obtained from
        if (value.isContainerSizeValue() && !astIsPointer(tok) && astIsContainer(tok))
            value.container = tok;

        if (settings.debugnormal)
            setSourceLocation(value, loc, tok);

        if (!tok->addValue(value))
            return;

        ConvertedValue truncated = truncateImplicitConversion(tok->astParent(), tok, value, settings);
        if (!truncated.valid || truncated.value.path < 0)
            return;
        value = std::move(truncated.value);

        Token *parent = tok->astParent();
        if (!parent)
            return;

        if (Token::simpleMatch(parent, ",") && !parent->isInitComma() && astIsRHS(tok)) {
            const Token* callParent = findParent(parent, [](const Token* p) {
                return !Token::simpleMatch(p, ",");
            });
            // Ensure that the comma isn't a function call
            if (!isFunctionCall(callParent, settings)) {
                setTokenValue(parent, std::move(value), settings);
                return;
            }
        }

        if (Token::simpleMatch(parent, "=") && astIsRHS(tok)) {
            setTokenValue(parent, value, settings);
            if (!value.isUninitValue())
                return;
        }

        if (value.isContainerSizeValue() && astIsContainer(tok)) {
            // .empty, .size, +"abc", +'a'
            if (Token::Match(parent, "+|==|!=") && parent->astOperand1() && parent->astOperand2()) {
                for (const Value &value1 : parent->astOperand1()->values()) {
                    if (value1.isImpossible())
                        continue;
                    for (const Value &value2 : parent->astOperand2()->values()) {
                        if (value2.isImpossible())
                            continue;
                        if (value1.path != value2.path)
                            continue;
                        Value result;
                        if (Token::Match(parent, "%comp%"))
                            result.valueType = Value::ValueType::INT;
                        else
                            result.valueType = Value::ValueType::CONTAINER_SIZE;

                        if (value1.isContainerSizeValue() && value2.isContainerSizeValue())
                            result.intvalue = calculate(parent->str(), value1.intvalue, value2.intvalue);
                        else if (value1.isContainerSizeValue() && value2.isTokValue() && value2.tokvalue->tokType() == Token::eString)
                            result.intvalue = calculate(parent->str(), value1.intvalue, MathLib::bigint(Token::getStrLength(value2.tokvalue)));
                        else if (value2.isContainerSizeValue() && value1.isTokValue() && value1.tokvalue->tokType() == Token::eString)
                            result.intvalue = calculate(parent->str(), MathLib::bigint(Token::getStrLength(value1.tokvalue)), value2.intvalue);
                        else
                            continue;

                        combineValueProperties(value1, value2, result);

                        if (Token::simpleMatch(parent, "==") && result.intvalue && !(value1.intvalue == 0 && value2.intvalue == 0))
                            continue;
                        if (Token::simpleMatch(parent, "!=") && !result.intvalue && !(value1.intvalue == 0 && value2.intvalue == 0))
                            continue;

                        setTokenValue(parent, std::move(result), settings);
                    }
                }
            }
            // an empty associative container implies that its default-inserted elements are empty as well
            if (Token::simpleMatch(parent, "[") && astIsLHS(tok) && astIsContainer(parent) &&
                tok->valueType()->container && tok->valueType()->container->stdAssociativeLike &&
                !value.isImpossible() && value.intvalue == 0)
                setTokenValue(parent, value, settings);
            Token* next = nullptr;
            const Library::Container::Yield yields = getContainerYield(parent, settings.library, next);
            if (yields == Library::Container::Yield::SIZE) {
                value.valueType = Value::ValueType::INT;
                value.container = nullptr;
                setTokenValue(next, std::move(value), settings);
            } else if (contains({Library::Container::Yield::BUFFER,
                                 Library::Container::Yield::BUFFER_NT,
                                 Library::Container::Yield::START_ITERATOR,
                                 Library::Container::Yield::END_ITERATOR,
                                 Library::Container::Yield::ITERATOR},
                                yields)) {
                // The returned pointer or iterator has as many elements available as the container
                if (yields == Library::Container::Yield::BUFFER_NT)
                    value.intvalue += 1; // ..plus the null terminator
                setTokenValue(next, std::move(value), settings);
            } else if (yields == Library::Container::Yield::EMPTY) {
                const Value::Bound bound = value.bound;
                const long long intvalue = value.intvalue;
                value.valueType = Value::ValueType::INT;
                value.container = nullptr;
                value.bound = Value::Bound::Point;
                if (value.isImpossible()) {
                    if (intvalue == 0)
                        value.setKnown();
                    else if ((bound == Value::Bound::Upper && intvalue > 0) ||
                             (bound == Value::Bound::Lower && intvalue < 0)) {
                        value.intvalue = 0;
                        value.setKnown();
                    } else
                        value.setPossible();
                } else {
                    value.intvalue = !value.intvalue;
                }
                setTokenValue(next, std::move(value), settings);
            }
            return;
        }

        if (value.isLifetimeValue()) {
            if (!isLifetimeBorrowed(parent, settings))
                return;
            if (value.lifetimeKind == Value::LifetimeKind::Iterator && astIsIterator(parent)) {
                setTokenValue(parent,std::move(value),settings);
            } else if (astIsPointer(tok) && astIsPointer(parent) && !parent->isUnaryOp("*") &&
                       (parent->isArithmeticalOp() || parent->isCast())) {
                setTokenValue(parent,std::move(value),settings);
            }
            return;
        }

        if (value.isUninitValue()) {
            if (Token::Match(tok, ". %var%"))
                setTokenValue(tok->next(), value, settings);
            if (parent->isCast()) {
                setTokenValue(parent, std::move(value), settings);
                return;
            }
            if (!value.subexpressions.empty() && Token::Match(parent, ". %var%")) {
                if (contains(value.subexpressions, parent->strAt(1)))
                    value.subexpressions.clear();
                else
                    return;
            }
            if (parent->isUnaryOp("&")) {
                value.indirect++;
                setTokenValue(parent, std::move(value), settings);
            } else if (Token::Match(parent, ". %var%") && parent->astOperand1() == tok && parent->astOperand2()) {
                if (parent->originalName() == "->" && value.indirect > 0)
                    value.indirect--;
                setTokenValue(parent->astOperand2(), std::move(value), settings);
            } else if (Token::Match(parent->astParent(), ". %var%") && parent->astParent()->astOperand1() == parent) {
                if (parent->astParent()->originalName() == "->" && value.indirect > 0)
                    value.indirect--;
                setTokenValue(parent->astParent()->astOperand2(), std::move(value), settings);
            } else if (parent->isUnaryOp("*") && value.indirect > 0) {
                value.indirect--;
                setTokenValue(parent, std::move(value), settings);
            }
            return;
        }

        // cast..
        if (const Token *castType = getCastTypeStartToken(parent, settings.library)) {
            if (contains({Value::ValueType::INT, Value::ValueType::SYMBOLIC}, value.valueType) &&
                Token::simpleMatch(parent->astOperand1(), "dynamic_cast"))
                return;
            const ValueType &valueType = ValueType::parseDecl(castType, settings);
            setTokenValueCast(parent, valueType, tok, std::move(value), settings);
        }

        else if (parent->str() == ":" && Token::simpleMatch(parent->astParent(), "?")) {
            const std::string condStr(tok == parent->astOperand1() ? "true" : "false");
            value.errorPath.emplace_back(parent->astParent()->astOperand1(), "Assuming condition '" + parent->astParent()->astOperand1()->expressionString() + "' is " + condStr);
            setTokenValue(parent,std::move(value),settings);
        }

        else if (parent->str() == "?" && tok->str() == ":" && tok == parent->astOperand2() && parent->astOperand1()) {
            // is condition always true/false?
            if (parent->astOperand1()->hasKnownValue()) {
                const Value &condvalue = parent->astOperand1()->values().front();
                const bool cond(condvalue.isTokValue() || (condvalue.isIntValue() && condvalue.intvalue != 0));
                if (cond && !tok->astOperand1()) { // true condition, no second operator
                    setTokenValue(parent, condvalue, settings);
                } else {
                    const Token *op = cond ? tok->astOperand1() : tok->astOperand2();
                    if (!op) // #7769 segmentation fault at setTokenValue()
                        return;
                    const std::list<Value> &values = op->values();
                    if (std::find(values.cbegin(), values.cend(), value) != values.cend())
                        setTokenValue(parent, std::move(value), settings);
                }
            } else if (!value.isImpossible()) {
                // is condition only depending on 1 variable?
                nonneg int varId = 0;
                bool ret = false;
                visitAstNodes(parent->astOperand1(),
                              [&](const Token *t) {
                    if (t->varId()) {
                        if (varId > 0 || value.varId != 0)
                            ret = true;
                        varId = t->varId();
                    } else if (t->str() == "(" && Token::Match(t->previous(), "%name%"))
                        ret = true; // function call
                    return ret ? ChildrenToVisit::done : ChildrenToVisit::op1_and_op2;
                });
                if (ret)
                    return;

                value.conditional = true;
                value.changeKnownToPossible();

                setTokenValue(parent, std::move(value), settings);
            }
        }

        else if (parent->str() == "?" && value.isIntValue() && tok == parent->astOperand1() && value.isKnown() &&
                 parent->astOperand2() && parent->astOperand2()->astOperand1() && parent->astOperand2()->astOperand2()) {
            const std::list<Value> &values = (value.intvalue == 0
                ? parent->astOperand2()->astOperand2()->values()
                : parent->astOperand2()->astOperand1()->values());

            for (const Value &v : values)
                setTokenValue(parent, v, settings);
        }

        // Offset of non null pointer is not null also
        else if (astIsPointer(tok) && Token::Match(parent, "+|-") &&
                 (parent->astOperand2() == nullptr || !astIsPointer(parent->astOperand2())) &&
                 value.isIntValue() && value.isImpossible() && value.intvalue == 0) {
            setTokenValue(parent, std::move(value), settings);
        }

        // Calculations..
        else if ((parent->isArithmeticalOp() || parent->isComparisonOp() || (parent->tokType() == Token::eBitOp) || (Token::Match(parent, "%assign%") && parent->str().size() > 1) ||
                  (parent->tokType() == Token::eLogicalOp)) &&
                 parent->astOperand1() && parent->astOperand2()) {

            const bool noninvertible = isNonInvertibleOperation(parent);

            // Skip operators with impossible values that are not invertible
            if (noninvertible && value.isImpossible())
                return;

            if (!value.isImpossible() && value.isIntValue() &&
                ((Token::Match(parent, "[&*]") && astIsIntegral(parent, true) && value.intvalue == 0) ||
                 (Token::simpleMatch(parent, "&&") && value.intvalue == 0) ||
                 (Token::simpleMatch(parent, "||") && value.intvalue != 0))) {
                value.bound = Value::Bound::Point;
                setTokenValue(parent, std::move(value), settings);
                return;
            }

            UnsignedWrapCheck wrapCheck(parent);

            const Token* const lhs = parent->astOperand1();
            const Token* const rhs = parent->astOperand2();
            // A subtraction that wraps for every pair of operand values still has a known interval;
            // report it instead of dropping the range-valued operands below.
            const auto hasRangeBoundValue = [](const Token* operand) {
                return std::any_of(operand->values().cbegin(), operand->values().cend(), [](const Value& v) {
                    return hasRangeBound(v);
                });
            };
            if (wrapCheck.mayWrap(settings) && parent->str() == "-" &&
                (hasRangeBoundValue(lhs) || hasRangeBoundValue(rhs))) {
                MathLib::biguint wrappedLower{};
                MathLib::biguint wrappedUpper{};
                if (getUnsignedWrappedSubtractionRange(parent, settings, wrappedLower, wrappedUpper)) {
                    // Report the interval the way type ranges are reported: as excluded values just
                    // outside it, which stays definite for later inference.
                    Value lowerValue(static_cast<MathLib::bigint>(wrappedLower) - 1);
                    lowerValue.setImpossible();
                    lowerValue.bound = Value::Bound::Upper;
                    setTokenValue(parent, std::move(lowerValue), settings);
                    Value upperValue(static_cast<MathLib::bigint>(wrappedUpper) + 1);
                    upperValue.setImpossible();
                    upperValue.bound = Value::Bound::Lower;
                    setTokenValue(parent, std::move(upperValue), settings);
                    return;
                }
            }
            const OperandValues values1 = convertOperandValues(parent, lhs, settings);
            const OperandValues values2 = convertOperandValues(parent, rhs, settings);
            for (const Value* value1 : values1.values) {
                for (const Value* value2 : values2.values)
                    setTokenValueBinaryOp(parent, *value1, *value2, wrapCheck, settings);
            }
        }

        // !
        else if (parent->str() == "!") {
            for (const Value &val : tok->values()) {
                if (!val.isIntValue())
                    continue;
                if (val.isImpossible() && val.intvalue != 0)
                    continue;
                Value v(val);
                if (val.isImpossible())
                    v.setKnown();
                else
                    v.intvalue = !v.intvalue;
                setTokenValue(parent, std::move(v), settings);
            }
        }

        // ~
        else if (parent->str() == "~") {
            for (const Value &val : tok->values()) {
                if (!val.isIntValue() || (val.isImpossible() && val.intvalue < 0))
                    continue;
                Value v(val);
                v.intvalue = ~v.intvalue;
                std::uint8_t bits = 0;
                if (tok->valueType() &&
                    tok->valueType()->sign == ValueType::Sign::UNSIGNED &&
                    tok->valueType()->pointer == 0) {
                    if (tok->valueType()->type == ValueType::Type::INT)
                        bits = settings.platform.int_bit;
                    else if (tok->valueType()->type == ValueType::Type::LONG)
                        bits = settings.platform.long_bit;
                }
                if (bits > 0 && bits < MathLib::bigint_bits) {
                    // ~ is only a decreasing bijection inside the unsigned range; a bound
                    // outside of it cannot be masked into a meaningful bound.
                    if (v.bound != Value::Bound::Point &&
                        (val.intvalue < 0 || val.intvalue > static_cast<MathLib::bigint>((1ULL<<bits) - 1)))
                        continue;
                    v.intvalue &= (1ULL<<bits) - 1;
                }
                // ~ is decreasing: swap the direction of range bounds
                if (v.bound == Value::Bound::Upper)
                    v.bound = Value::Bound::Lower;
                else if (v.bound == Value::Bound::Lower)
                    v.bound = Value::Bound::Upper;
                setTokenValue(parent, std::move(v), settings);
            }
        }

        // unary minus
        else if (parent->isUnaryOp("-") && !astIsUnsigned(parent)) {
            for (const Value &val : tok->values()) {
                if (val.isSymbolicValue() && val.isImpossible() && val.tokvalue &&
                    val.bound != Value::Bound::Point) {
                    std::list<Value> symbolicValues;
                    std::copy_if(val.tokvalue->values().cbegin(),
                                 val.tokvalue->values().cend(),
                                 std::back_inserter(symbolicValues),
                                 [&](const Value& symbolicValue) {
                        return symbolicValue.path == 0 || symbolicValue.path == val.path;
                    });
                    const std::vector<MathLib::bigint> range = val.bound == Value::Bound::Upper
                        ? ::getMinValue(::makeIntegralInferModel(), symbolicValues)
                        : ::getMaxValue(::makeIntegralInferModel(), symbolicValues);
                    if (range.empty() || range.front() == std::numeric_limits<MathLib::bigint>::min())
                        continue;
                    const MathLib::bigint negated = -range.front();
                    if ((val.intvalue > 0 && negated < std::numeric_limits<MathLib::bigint>::min() + val.intvalue) ||
                        (val.intvalue < 0 && negated > std::numeric_limits<MathLib::bigint>::max() + val.intvalue))
                        continue;
                    Value v(val);
                    v.valueType = Value::ValueType::INT;
                    v.tokvalue = nullptr;
                    v.intvalue = negated - val.intvalue;
                    v.invertBound();
                    setTokenValue(parent, std::move(v), settings);
                    continue;
                }
                if (!val.isIntValue() && !val.isFloatValue())
                    continue;
                Value v(val);
                if (v.isIntValue()) {
                    if (v.intvalue == LLONG_MIN)
                        // Value can't be inverted
                        continue;
                    v.intvalue = -v.intvalue;
                } else
                    v.floatValue = -v.floatValue;
                v.invertBound();
                setTokenValue(parent, std::move(v), settings);
            }
        }

        // increment
        else if (parent->str() == "++") {
            for (const Value &val : tok->values()) {
                if (!val.isIntValue() && !val.isFloatValue() && !val.isSymbolicValue())
                    continue;
                Value v(val);
                if (parent == tok->previous()) {
                    if (v.isIntValue() || v.isSymbolicValue()) {
                        const ValueType *dst = tok->valueType();
                        if (dst) {
                            const size_t sz = dst->getSizeOf(settings, ValueType::Accuracy::ExactOrZero, ValueType::SizeOf::Pointer);
                            MathLib::bigint newvalue = ValueFlow::truncateIntValue(v.intvalue + 1, sz, dst, settings.platform);
                            if (v.bound != ValueFlow::Value::Bound::Point) {
                                if (newvalue < v.intvalue) {
                                    v.invertBound();
                                    newvalue -= 2;
                                }
                            }
                            v.intvalue = newvalue;
                        } else {
                            v.intvalue = v.intvalue + 1;
                        }
                    }
                    else
                        v.floatValue = v.floatValue + 1.0;
                }
                setTokenValue(parent, std::move(v), settings);
            }
        }

        // decrement
        else if (parent->str() == "--") {
            for (const Value &val : tok->values()) {
                if (!val.isIntValue() && !val.isFloatValue() && !val.isSymbolicValue())
                    continue;
                Value v(val);
                if (parent == tok->previous()) {
                    if (v.isIntValue() || v.isSymbolicValue()) {
                        const ValueType *dst = tok->valueType();
                        if (dst) {
                            const size_t sz = dst->getSizeOf(settings, ValueType::Accuracy::ExactOrZero, ValueType::SizeOf::Pointer);
                            MathLib::bigint newvalue = ValueFlow::truncateIntValue(v.intvalue - 1, sz, dst, settings.platform);
                            if (v.bound != ValueFlow::Value::Bound::Point) {
                                if (newvalue > v.intvalue) {
                                    v.invertBound();
                                    newvalue += 2;
                                }
                            }
                            v.intvalue = newvalue;
                        } else {
                            v.intvalue = v.intvalue - 1;
                        }
                    }
                    else
                        v.floatValue = v.floatValue - 1.0;
                }
                setTokenValue(parent, std::move(v), settings);
            }
        }

        // C++ init
        else if (parent->str() == "{" && Token::simpleMatch(parent->previous(), "= {") &&
                 Token::simpleMatch(parent->link(), "} ;")) {
            const Token* lhs = parent->previous()->astOperand1();
            if (lhs && lhs->valueType()) {
                if (lhs->valueType()->isIntegral() || lhs->valueType()->isFloat() || (lhs->valueType()->pointer > 0 && value.isIntValue())) {
                    setTokenValue(parent, std::move(value), settings);
                }
            }
        }

        else if (Token::Match(parent, ":: %name%") && parent->astOperand2() == tok) {
            setTokenValue(parent, std::move(value), settings);
        }

        // Calling std::size or std::empty on an array
        else if (value.isTokValue() && Token::simpleMatch(value.tokvalue, "{") && tok->variable() &&
                 tok->variable()->isArray() && Token::Match(parent->previous(), "%name% (") && astIsRHS(tok)) {
            std::vector<const Token*> args = getArguments(value.tokvalue);
            if (const Library::Function* f = settings.library.getFunction(parent->previous())) {
                if (f->containerYield == Library::Container::Yield::SIZE) {
                    value.valueType = Value::ValueType::INT;
                    value.intvalue = args.size();
                    setTokenValue(parent, std::move(value), settings);
                } else if (f->containerYield == Library::Container::Yield::EMPTY) {
                    value.intvalue = args.empty();
                    value.valueType = Value::ValueType::INT;
                    setTokenValue(parent, std::move(value), settings);
                }
            }
        }

        // C++ constructor
        else if (value.isIntValue() && parent->str() == "{" && parent->valueType() && (parent->valueType()->isIntegral() || parent->valueType()->pointer > 0)) {
            setTokenValue(parent, std::move(value), settings);
        }
    }
}
