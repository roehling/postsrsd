/* PostSRSd - Sender Rewriting Scheme daemon for Postfix
 * Copyright 2012-2026 Timo Röhling <timo@gaussglocke.de>
 * SPDX-License-Identifier: GPL-3.0-only
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */
#include "common.h"
#include "netstring.h"

#include <check.h>
#include <stdio.h>
#include <unistd.h>

START_TEST(netstring_encode_test)
{
    char buffer[16];
    char* result;
    size_t length;

    result = netstring_encode("PostSRSd", 8, buffer, sizeof(buffer), &length);
    ck_assert_ptr_nonnull(result);
    ck_assert_uint_eq(length, 11);
    ck_assert_mem_eq(result, "8:PostSRSd,", length);

    result =
        netstring_encode("ItBarelyFits", 12, buffer, sizeof(buffer), &length);
    ck_assert_ptr_nonnull(result);
    ck_assert_uint_eq(length, 16);
    ck_assert_mem_eq(result, "12:ItBarelyFits,", length);

    result =
        netstring_encode("ItDoesNotFit!", 13, buffer, sizeof(buffer), &length);
    ck_assert_ptr_null(result);

    result = netstring_encode(NULL, 0, buffer, sizeof(buffer), &length);
    ck_assert_ptr_null(result);

    result = netstring_encode("", 0, buffer, sizeof(buffer), &length);
    ck_assert_ptr_nonnull(result);
    ck_assert_uint_eq(length, 3);
    ck_assert_mem_eq(result, "0:,", length);
}
END_TEST

START_TEST(netstring_decode_test)
{
    char buffer[17];
    char* result;
    size_t length;

    result =
        netstring_decode("8:PostSRSd,", 12, buffer, sizeof(buffer), &length);
    ck_assert_ptr_nonnull(result);
    ck_assert_uint_eq(length, 8);
    ck_assert_mem_eq(result, "PostSRSd", length);

    result = netstring_decode("16:0123456789abcdef,", 21, buffer,
                              sizeof(buffer), &length);
    ck_assert_ptr_nonnull(result);
    ck_assert_uint_eq(length, 16);
    ck_assert_mem_eq(result, "0123456789abcdef", length);

    result = netstring_decode("0:,", 4, buffer, sizeof(buffer), &length);
    ck_assert_ptr_nonnull(result);
    ck_assert_uint_eq(length, 0);

    result = netstring_decode(NULL, 0, buffer, sizeof(buffer), &length);
    ck_assert_ptr_null(result);

    result = netstring_decode("1a,", 4, buffer, sizeof(buffer), &length);
    ck_assert_ptr_null(result);

    result = netstring_decode("1:a*", 5, buffer, sizeof(buffer), &length);
    ck_assert_ptr_null(result);

    result = netstring_decode("0x1:a,", 7, buffer, sizeof(buffer), &length);
    ck_assert_ptr_null(result);

    result = netstring_decode("2:,", 3, buffer, sizeof(buffer), &length);
    ck_assert_ptr_null(result);

    result = netstring_decode("0:", 2, buffer, sizeof(buffer), &length);
    ck_assert_ptr_null(result);
}
END_TEST

START_TEST(netstring_io_test)
{
    int written;
    char* data;
    char buffer[16];
    size_t length;
    char template[] = "netstring.XXXXXX";
    int f = mkstemp(template);
    ck_assert_int_ge(f, 0);
    unlink(template);

    written = netstring_write(f, "PostSRSd", 8);
    ck_assert_int_eq(written, 11);
    written = netstring_write(f, "", 0);
    ck_assert_int_eq(written, 3);
    written = netstring_write(f, "0123456789abcdefgh", 17);
    ck_assert_int_eq(written, 21);

    ck_assert_int_eq(lseek(f, 0, SEEK_SET), 0);

    data = netstring_read(f, buffer, sizeof(buffer), &length);
    ck_assert_ptr_nonnull(data);
    ck_assert_uint_eq(length, 8);
    ck_assert_mem_eq(data, "PostSRSd", length);

    data = netstring_read(f, buffer, sizeof(buffer), &length);
    ck_assert_ptr_nonnull(data);
    ck_assert_uint_eq(length, 0);

    data = netstring_read(f, buffer, sizeof(buffer), &length);
    ck_assert_ptr_null(data);

    ck_assert_int_eq(lseek(f, 0, SEEK_SET), 0);
    ck_assert_int_eq(ftruncate(f, 0), 0);
    ck_assert_int_eq(write(f, "3:abc,4:abcde", 13), 13);

    ck_assert_int_eq(lseek(f, 0, SEEK_SET), 0);
    data = netstring_read(f, buffer, sizeof(buffer), &length);
    ck_assert_ptr_nonnull(data);
    ck_assert_uint_eq(length, 3);
    ck_assert_mem_eq(data, "abc", length);

    data = netstring_read(f, buffer, sizeof(buffer), &length);
    ck_assert_ptr_null(data);

    ck_assert_int_eq(lseek(f, 0, SEEK_SET), 0);
    ck_assert_int_eq(ftruncate(f, 0), 0);
    ck_assert_int_eq(write(f, "999:obviously too short,", 24), 24);

    ck_assert_int_eq(lseek(f, 0, SEEK_SET), 0);
    data = netstring_read(f, buffer, sizeof(buffer), &length);
    ck_assert_ptr_null(data);
    close(f);
}
END_TEST

BEGIN_TEST_SUITE(netstring)
ADD_TEST(netstring_encode_test)
ADD_TEST(netstring_decode_test)
ADD_TEST(netstring_io_test)
END_TEST_SUITE()
TEST_MAIN(netstring)
