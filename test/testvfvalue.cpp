/*
 * Cppcheck - A tool for static C/C++ code analysis
 * Copyright (C) 2007-2025 Cppcheck team.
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

#include "fixture.h"
#include "vfvalue.h"

#include <climits>

class TestValueFlowValue : public TestFixture {
public:
    TestValueFlowValue() : TestFixture("TestValueFlowValue") {}

private:
    void run() override {
        TEST_CASE(toString);
        TEST_CASE(invertRange);
    }

    void toString() const {
        {
            ValueFlow::Value v;
            ASSERT_EQUALS("0", v.toString());
            v.intvalue = -1;
            ASSERT_EQUALS("-1", v.toString());
        }
        {
            ValueFlow::Value v;
            v.valueType = ValueFlow::Value::ValueType::FLOAT;
            ASSERT_EQUALS("0.0", v.toString());
            v.floatValue = 0.0000000000001;
            ASSERT_EQUALS("1e-13", v.toString());
        }
    }

    void invertRange() const {
        {
            ValueFlow::Value v(2, ValueFlow::Value::Bound::Upper);
            v.invertRange();
            ASSERT_EQUALS_ENUM(ValueFlow::Value::Bound::Lower, v.bound);
            ASSERT_EQUALS(3, v.intvalue);
        }
        // a bound at the limit of the type wraps instead of overflowing a signed integer
        {
            ValueFlow::Value v(LLONG_MAX, ValueFlow::Value::Bound::Upper);
            v.invertRange();
            ASSERT_EQUALS_ENUM(ValueFlow::Value::Bound::Lower, v.bound);
            ASSERT_EQUALS(LLONG_MIN, v.intvalue);
        }
        {
            ValueFlow::Value v(LLONG_MIN, ValueFlow::Value::Bound::Lower);
            v.invertRange();
            ASSERT_EQUALS_ENUM(ValueFlow::Value::Bound::Upper, v.bound);
            ASSERT_EQUALS(LLONG_MAX, v.intvalue);
        }
    }
};

REGISTER_TEST(TestValueFlowValue)
