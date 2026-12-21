#!/usr/bin/env python3
"""Parser checks for the decomp function list: python3 tools/decomp_build/test_gen.py"""
import os
import tempfile
import unittest

import gen


def write_tree(root, files, hooks=""):
    for name, text in files.items():
        path = os.path.join(root, name)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", encoding="utf-8") as handle:
            handle.write(text)
    os.makedirs(os.path.join(root, "hooks"), exist_ok=True)
    with open(os.path.join(root, "hooks", "test.ini"), "w", encoding="utf-8") as handle:
        handle.write(hooks)


class Collect(unittest.TestCase):
    def test_body_is_a_candidate_and_a_declaration_is_not(self):
        with tempfile.TemporaryDirectory() as root:
            write_tree(root, {
                "src/a.cpp": """
// Address: 0x02000010
s32 plain(s32 value)
{
    return value;
}

// Address: 0x02000020
void only_declared(s32 value);
""",
            })
            funcs, skipped = gen.collect(root, os.path.join(root, "hooks"))
            self.assertEqual([f.addr for f in funcs], [0x02000010])
            self.assertIn("static_cast<s32>(c->r[3])", funcs[0].call[0])
            self.assertTrue(any(addr == 0x02000020 for addr, _w, why in skipped) is False)

    def test_port_hook_stays_off_the_list(self):
        with tempfile.TemporaryDirectory() as root:
            write_tree(root, {
                "src/a.cpp": """
// Address: 0x02000030
void hooked()
{
}
""",
            }, hooks="[02000030]\n")
            funcs, skipped = gen.collect(root, os.path.join(root, "hooks"))
            self.assertEqual(funcs, [])
            self.assertIn("port hook", skipped[0][2])

    def test_site_hook_does_not_stay_off_the_list(self):
        with tempfile.TemporaryDirectory() as root:
            write_tree(root, {
                "src/a.cpp": """
// Address: 0x02000030
void site_hooked()
{
}
""",
            }, hooks="[02000030]\nsite = true\n")
            funcs, skipped = gen.collect(root, os.path.join(root, "hooks"))
            self.assertEqual([f.addr for f in funcs], [0x02000030])
            self.assertEqual(skipped, [])

    def test_method_reads_r3_and_r4(self):
        with tempfile.TemporaryDirectory() as root:
            write_tree(root, {
                "src/a.cpp": """
class Boot {
public:
    // Address: 0x02000040
    bool go(const Item& item)
    {
        return true;
    }
};
""",
            })
            funcs, _skipped = gen.collect(root, os.path.join(root, "hooks"))
            text = "\n".join(funcs[0].call)
            self.assertIn("reinterpret_cast<Boot*>", text)
            self.assertIn("c->r[4]", text)
            self.assertIn("self->Boot::go(", text)


class Guest(unittest.TestCase):
    def test_declaration_calls_the_recompiled_function(self):
        text = """
// Address: 0x029F1594
void* sub_029F1594(u32 size);
"""
        out = gen._prepare_source(text, set())
        self.assertIn("decomp::call<void*>(0x029F1594u, size)", out)

    def test_unnamed_parameter_gets_a_name(self):
        text = """
// Address: 0x024EFA44
bool setCharModelSource_(const FFLStoreData* p_store_data, u16);
"""
        out = gen._prepare_source(text, set())
        self.assertIn("u16 a1", out)
        self.assertIn("decomp::call<bool>(0x024EFA44u, p_store_data, a1)", out)

    def test_class_return_stays_a_declaration(self):
        text = """
// Address: 0x024F01E0
sead::Color4f getFavoriteColor() const;
"""
        out = gen._prepare_source(text, set())
        self.assertNotIn("decomp::call<", out)

    def test_defined_address_stays_a_declaration(self):
        text = """
// Address: 0x029F1594
void* sub_029F1594(u32 size);
"""
        out = gen._prepare_source(text, {0x029F1594})
        self.assertNotIn("decomp::call<", out)

    def test_guest_word_and_function_pointer(self):
        text = """
using AllocFn = void* (*)(void*, u32, u32);
void demo(void* p, void* q)
{
    u32 v = *reinterpret_cast<u32*>(p + 4);
    *reinterpret_cast<void**>(p) = q;
    AllocFn alloc = reinterpret_cast<AllocFn>(*reinterpret_cast<u32*>(v + 0x34));
    alloc(p, v, 4u);
}
"""
        out = gen._prepare_source(text, set())
        self.assertIn("decomp::be32(p + 4)", out)
        self.assertIn("decomp::beptr<void*>(p)", out)
        self.assertIn("decomp::make_fn<void*, void*, u32, u32>(decomp::fn_addr(v + 0x34))", out)

    def test_reused_function_alias_keeps_each_signature(self):
        text = """
using Fn = void* (*)(void*, size_t, u32);
void* alloc(void* heap)
{
    Fn fn = reinterpret_cast<Fn>(*reinterpret_cast<u32*>(heap));
    return fn(heap, 4u, 4u);
}
using Fn = void (*)(void*, void*);
void free_one(void* heap, void* memory)
{
    Fn fn = reinterpret_cast<Fn>(*reinterpret_cast<u32*>(heap));
    fn(heap, memory);
}
"""
        out = gen._prepare_source(text, set())
        self.assertIn("decomp::make_fn<void*, void*, size_t, u32>", out)
        self.assertIn("decomp::make_fn<void, void*, void*>", out)

    def test_auto_function_pointer_uses_the_alias(self):
        text = """
using Fn = u32 (*)(void*, u32);
u32 call(void* obj)
{
    auto fn = reinterpret_cast<Fn>(*reinterpret_cast<void**>(obj));
    return fn(obj, 4u);
}
"""
        out = gen._prepare_source(text, set())
        self.assertIn("decomp::make_fn<u32, void*, u32>(decomp::fn_addr(obj))", out)


class Scope(unittest.TestCase):
    def test_line_comment_does_not_hide_following_class(self):
        text = """
// vtbl Address: 0x1003B0F4
class FireBallBase : public ActorState
{
    // Address: 0x02171854
    virtual void changeZpos()
    {
    }
};
"""
        scopes = gen.line_classes(text)
        lines = text.splitlines()
        for i, line in enumerate(lines):
            if "changeZpos" in line or "02171854" in line:
                self.assertEqual(scopes[i], "FireBallBase", msg="line %d %r scope=%r" % (i + 1, line, scopes[i]))

    def test_header_inline_address_is_skipped(self):
        with tempfile.TemporaryDirectory() as root:
            write_tree(root, {
                "include/bullet/Toy.h": """
// vtbl Address: 0x10000000
class Toy
{
public:
    // Address: 0x02171854
    virtual void changeZpos()
    {
    }
};
""",
                "src/bullet/Toy.cpp": """
// Address: 0x02171860
void Toy::other()
{
}
""",
            })
            funcs, skipped = gen.collect(root, os.path.join(root, "hooks"))
            self.assertTrue(any(why == "header inline body" for _a, _w, why in skipped))
            self.assertEqual(len(funcs), 1)
            text = "\n".join(funcs[0].call)
            self.assertIn("auto* self = reinterpret_cast<Toy*>", text)
            self.assertIn("self->Toy::other()", text)

    def test_template_class_address_is_skipped(self):
        with tempfile.TemporaryDirectory() as root:
            write_tree(root, {
                "src/state/FState.cpp": """
template <typename T>
class FState
{
public:
    // Address: 0x0200AF48
    const StateID* getStateID() const { return mStateID; }
};
""",
            })
            funcs, skipped = gen.collect(root, os.path.join(root, "hooks"))
            self.assertEqual(funcs, [])
            self.assertTrue(any(why == "template class method" for _a, _w, why in skipped))

    def test_cafe_shim_widens_u32_ptr_casts(self):
        with tempfile.TemporaryDirectory() as root:
            write_tree(root, {
                "lib/Eft/include/nw/eft/eft_Shader.h": """
inline void f(const Res* res) {
    const StripeData* p = reinterpret_cast<const StripeData*>((u32)res + res->off);
}
""",
                "lib/Eft/include/nw/eft/eft_Emitter.h": """
inline const void* g(const Res* res) {
    return reinterpret_cast<const void*>((u32)res + res->off);
}
""",
            })
            out = os.path.join(root, "out")
            written = gen.write_cafe_shims(out, root)
            self.assertEqual(len(written), 2)
            with open(written[0], encoding="utf-8") as handle:
                text = handle.read()
            self.assertIn("static_cast<u32>(reinterpret_cast<uintptr_t>(res))", text)
            self.assertNotIn("(u32)res", text)


class Glue(unittest.TestCase):
    def test_opted_in_source_is_written_under_glue(self):
        with tempfile.TemporaryDirectory() as root:
            src = os.path.join(root, "src", "course.cpp")
            os.makedirs(os.path.dirname(src), exist_ok=True)
            with open(src, "w", encoding="utf-8") as handle:
                handle.write("""
// Address: 0x024D3918
bool sub_024D3918(u32 course_no)
{
    return course_no == 0x28u;
}

// Address: 0x024D3928
bool isStaffCredit(u32 course_no)
{
    return sub_024D3918(course_no);
}

/* NSMBU glue (tools/verify/autoglue.py)
*/
""")
            out = os.path.join(root, "out")
            os.makedirs(out, exist_ok=True)
            path = gen._include_path(out, src, set())
            self.assertIn(os.path.join("out", "glue"), path.replace("\\", "/"))
            with open(path, encoding="utf-8") as handle:
                text = handle.read()
            self.assertIn("decomp::call<bool>(0x024D3918u", text)
            self.assertIn("bool sub_024D3918(u32 course_no)", text)

    def test_if0_sketch_is_not_a_slot(self):
        with tempfile.TemporaryDirectory() as root:
            write_tree(root, {
                "src/a.cpp": """
// Address: 0x02000010
void live()
{
}

#if 0 // not a decomp slot until verified
// Address: 0x02000020
void sketched()
{
    /* Sketch:
     * return;
     */
}
#endif
""",
            })
            funcs, skipped = gen.collect(root, os.path.join(root, "hooks"))
            self.assertEqual([f.addr for f in funcs], [0x02000010])
            self.assertFalse(any(addr == 0x02000020 for addr, _w, _why in skipped))

    def test_lib_address_body_is_collected(self):
        with tempfile.TemporaryDirectory() as root:
            write_tree(root, {
                "lib/sead/modules/src/codec/Hash.cpp": """
// Address: 0x02A00010
u32 calc(u32 value)
{
    return value ^ 1u;
}
""",
            })
            funcs, skipped = gen.collect(root, os.path.join(root, "hooks"))
            self.assertEqual([f.addr for f in funcs], [0x02A00010])
            self.assertTrue(any("lib" in f.path.replace("\\", "/") for f in funcs))
            self.assertEqual(skipped, [])

    def test_lib_opted_in_source_is_written_under_glue(self):
        with tempfile.TemporaryDirectory() as root:
            src = os.path.join(root, "lib", "sead", "modules", "src", "codec", "Hash.cpp")
            os.makedirs(os.path.dirname(src), exist_ok=True)
            with open(src, "w", encoding="utf-8") as handle:
                handle.write("""
static u32 sTable[4];

// Address: 0x02A00020
u32 calc(u32 value)
{
    return sTable[value & 3u];
}

/* NSMBU glue (tools/verify/autoglue.py)
data sTable 10001000
*/
""")
            out = os.path.join(root, "out")
            os.makedirs(out, exist_ok=True)
            # Avoid RPX image for this unit test: inject a tiny fake image region.
            import sys
            verify = os.path.join(os.path.dirname(__file__), "..", "verify")
            sys.path.insert(0, verify)
            import autoglue
            autoglue._image = [(0x10001000, b"\x00" * 16)]
            autoglue._bss = []
            path = gen._include_path(out, src, set())
            self.assertIn(os.path.join("out", "glue"), path.replace("\\", "/"))
            with open(path, encoding="utf-8") as handle:
                text = handle.read()
            self.assertIn("decomp::object_at", text)
            self.assertIn("sTable", text)


if __name__ == "__main__":
    unittest.main()
