#!/usr/bin/env python3
"""Self-test for Phase A autoglue (no RPX image required for call/data rewrite)."""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import autoglue


SRC = r'''
#include <cstdint>

// Address: 0x024D3918
bool sub_024D3918(uint32_t course_no)
{
    return course_no == 0x28u;
}

// Address: 0x024D3928
bool CourseInfo::isStaffCredit() const
{
    return sub_024D3918(static_cast<uint32_t>(course_no));
}

static u32 sTable[2] = {1, 2};

/* NSMBU glue (tools/verify/autoglue.py)
data sTable 10001000
*/
'''


def main():
    fails = 0

    # Call rewrite: strip data line so image.bin is not required.
    text = SRC.replace("data sTable 10001000\n", "")
    out = autoglue.transform(text, "x.cpp")
    if "decomp::call<bool>(0x024D3918u" not in out:
        print("FAIL: sub_ call was not rewritten to decomp::call")
        fails += 1
    else:
        print("ok   sub_ call -> decomp::call")
    if "bool sub_024D3918(uint32_t course_no)" not in out:
        print("FAIL: sub_ definition was rewritten")
        fails += 1
    else:
        print("ok   sub_ definition kept")

    # data rewrite with mocked image (no real RPX)
    autoglue._image = [(0x10001000, b"\x00" * 8)]
    autoglue._bss = []
    out = autoglue.transform(SRC, "x.cpp")
    if "decomp::object_at<" not in out or "0x10001000u" not in out:
        print("FAIL: data static was not rewritten to object_at")
        fails += 1
    else:
        print("ok   data static -> object_at")
    if "static u32 sTable[2] = {1, 2};" in out:
        print("FAIL: host static initialiser left in place")
        fails += 1
    else:
        print("ok   host static initialiser removed")

    bad = "int x;\n/* NSMBU glue\nbogus line\n*/\n"
    try:
        autoglue.parse_glue(bad)
        print("FAIL: expected GlueError on bad glue line")
        fails += 1
    except autoglue.GlueError:
        print("ok   bad glue line rejected")

    if not autoglue.has_glue(SRC):
        print("FAIL: has_glue missed NSMBU block")
        fails += 1
    else:
        print("ok   has_glue")

    print("autoglue self-test: %s" % ("FAIL" if fails else "PASS"))
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
