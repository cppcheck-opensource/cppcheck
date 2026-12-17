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

#ifndef vfCommonH
#define vfCommonH

#include "config.h"
#include "mathlib.h"
#include "sourcelocation.h"
#include "symboldatabase.h"

#include <cstddef>
#include <list>
#include <limits>
#include <string>

class Token;
class Settings;
class Platform;
class Library;

namespace ValueFlow
{
    class Value;
}

namespace ValueFlow
{
    bool getMinMaxValues(const ValueType* vt, const Platform& platform, MathLib::bigint& minValue, MathLib::bigint& maxValue);

    /** Does every value of 'src' convert to 'dst' without changing its value? Both types must be
     *  integral, non-pointer, and of known signedness. */
    bool isValueRangePreservingIntegralConversion(const ValueType* src, const ValueType* dst, const Platform& platform);

    /** Does every value 'src' can hold convert to 'dst' without changing its value? Takes the
     *  impossible bounds in 'srcValues' into account: they prove a narrower interval for the source,
     *  which may fit 'dst' even when the whole range of 'src' does not. */
    bool isValueRangePreservingIntegralConversion(const ValueType* src, const ValueType* dst, const std::list<Value>& srcValues, const Platform& platform);

    /** Is 'tok' an unsigned '+'/'-'/'*' whose result may wrap? */
    bool isUnsignedArithmeticResult(const Token* tok);

    /** The way an in-place arithmetic update ('+=', '-=', '*=', '++', '--') moves a value. */
    enum class ArithmeticDirection : std::uint8_t {
        Increase,
        Decrease,
        Either /**< '*', which can move the value either way */
    };

    /** Can an in-place update in direction 'dir' whose rhs magnitude is 'step' wrap the integral
     *  variable of type 'vt' whose impossible range bounds are 'values'? The update leaves the bounds
     *  at the end it moves towards: only there can the stored value reach a limit of its type and wrap
     *  around. 'step' is the non-negative update magnitude. 'Either', or a negative 'step' that cannot
     *  be negated, cannot be proven wrap free, so any type that can wrap at all may wrap. */
    bool canWrapInPlaceArithmetic(const ValueType* vt,
                                  const std::list<Value>& values,
                                  ArithmeticDirection dir,
                                  const Settings& settings,
                                  MathLib::bigint step = 1);

    MathLib::bigint truncateIntValue(MathLib::bigint value, size_t value_size, const ValueType* dst, const Platform& platform);

    /** Is the value at a limit of its type, standing for any value beyond? */
    inline bool isSaturated(MathLib::bigint value)
    {
        return value == std::numeric_limits<MathLib::bigint>::max() || value == std::numeric_limits<MathLib::bigint>::min();
    }

    Token * valueFlowSetConstantValue(Token *tok, const Settings &settings);

    Value castValue(Value value, ValueType::Sign sign, nonneg int bit);

    std::string debugString(const Value& v);

    void setSourceLocation(Value& v,
                           SourceLocation ctx,
                           const Token* tok,
                           SourceLocation local = SourceLocation::current());

    MathLib::bigint valueFlowGetStrLength(const Token* tok, const Library& library);
}

#endif // vfCommonH
