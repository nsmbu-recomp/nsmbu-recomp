package host

import "core:c"
import "core:c/libc"

@(private = "file")
BATCH_K_MAX_PIECES :: 256

@(private = "file")
BATCH_NPOS :: -1

@(private = "file")
batch_lit :: proc(s: string) -> [^]u8 {
	return ([^]u8)(raw_data(s))
}

@(private = "file")
batch_ident_char :: proc(c: u8) -> bool {
	return (c >= '0' && c <= '9') ||
	       (c >= 'A' && c <= 'Z') ||
	       (c >= 'a' && c <= 'z') ||
	       c == '_'
}

@(private = "file")
batch_bytes_eq :: proc(a: [^]u8, a_len: int, b: [^]u8, b_len: int) -> bool {
	if a_len != b_len {
		return false
	}
	for i in 0 ..< a_len {
		if a[i] != b[i] {
			return false
		}
	}
	return true
}

@(private = "file")
batch_find_sub :: proc(text: [^]u8, text_len: int, needle: [^]u8, needle_len: int, from: int) -> int {
	if needle_len == 0 || from < 0 {
		return BATCH_NPOS
	}
	if from > text_len {
		return BATCH_NPOS
	}
	limit := text_len - needle_len
	for at := from; at <= limit; at += 1 {
		if batch_bytes_eq(&text[at], needle_len, needle, needle_len) {
			return at
		}
	}
	return BATCH_NPOS
}

@(private = "file")
batch_rfind_sub :: proc(text: [^]u8, text_len: int, needle: [^]u8, needle_len: int, before: int) -> int {
	if needle_len == 0 || before <= 0 {
		return BATCH_NPOS
	}
	end := before
	if end > text_len {
		end = text_len
	}
	if end < needle_len {
		return BATCH_NPOS
	}
	for at := end - needle_len; at >= 0; at -= 1 {
		if batch_bytes_eq(&text[at], needle_len, needle, needle_len) {
			return at
		}
	}
	return BATCH_NPOS
}

@(private = "file")
batch_find_word :: proc(text: [^]u8, text_len: int, word: [^]u8, word_len: int, from: int) -> int {
	if word_len == 0 || from < 0 {
		return text_len + 1
	}
	if from > text_len {
		return text_len + 1
	}
	at := from
	for {
		found := batch_find_sub(text, text_len, word, word_len, at)
		if found == BATCH_NPOS {
			return text_len + 1
		}
		before := found == 0 || !batch_ident_char(text[found - 1])
		after := found + word_len >= text_len || !batch_ident_char(text[found + word_len])
		if before && after {
			return found
		}
		at = found + 1
		if at > text_len {
			return text_len + 1
		}
	}
}

@(private = "file")
batch_u32_to_dec :: proc(n: u32, buf: [^]u8, cap: int) -> int {
	if cap < 1 {
		return 0
	}
	if n == 0 {
		buf[0] = '0'
		return 1
	}
	tmp: [10]u8
	t := 0
	v := n
	for v > 0 {
		tmp[t] = u8('0' + (v % 10))
		t += 1
		v /= 10
	}
	if t > cap {
		return 0
	}
	for i in 0 ..< t {
		buf[i] = tmp[t - 1 - i]
	}
	return t
}

@(private = "file")
batch_write_bytes :: proc(dst: [^]u8, dst_cap: int, dst_len: ^int, src: [^]u8, src_len: int) -> bool {
	if dst_len^ + src_len > dst_cap {
		return false
	}
	if src_len > 0 {
		libc.memcpy(rawptr(&dst[dst_len^]), rawptr(src), libc.size_t(src_len))
	}
	dst_len^ += src_len
	return true
}

@(private = "file")
batch_set_why :: proc(why_buf: [^]u8, why_cap: c.int, why_len: ^c.int, ok: ^c.bool, msg: [^]u8, msg_len: int) {
	ok^ = false
	if why_buf == nil || why_len == nil || why_cap < 1 {
		return
	}
	n := msg_len
	if n > int(why_cap) {
		n = int(why_cap)
	}
	if n > 0 {
		libc.memcpy(why_buf, msg, libc.size_t(n))
	}
	why_len^ = c.int(n)
}

@(private = "file")
batch_buffer_fail :: proc(why_buf: [^]u8, why_cap: c.int, why_len: ^c.int, ok: ^c.bool) {
	msg := batch_lit("buffer")
	batch_set_why(why_buf, why_cap, why_len, ok, msg, 6)
}

@(private = "file")
batch_buf_replace :: proc(
	text: [^]u8,
	text_len: ^int,
	text_cap: int,
	start: int,
	old_len: int,
	new: [^]u8,
	new_len: int,
	why_buf: [^]u8,
	why_cap: c.int,
	why_len: ^c.int,
	ok: ^c.bool,
) -> bool {
	if start < 0 || old_len < 0 || start + old_len > text_len^ {
		return false
	}
	delta := new_len - old_len
	new_total := text_len^ + delta
	if new_total > text_cap {
		batch_buffer_fail(why_buf, why_cap, why_len, ok)
		return false
	}
	if delta != 0 {
		tail := text_len^ - start - old_len
		libc.memmove(rawptr(&text[start + new_len]), rawptr(&text[start + old_len]), libc.size_t(tail))
	}
	if new_len > 0 {
		libc.memcpy(rawptr(&text[start]), rawptr(new), libc.size_t(new_len))
	}
	text_len^ = new_total
	return true
}

@(private = "file")
batch_buf_insert :: proc(
	text: [^]u8,
	text_len: ^int,
	text_cap: int,
	at: int,
	data: [^]u8,
	data_len: int,
	why_buf: [^]u8,
	why_cap: c.int,
	why_len: ^c.int,
	ok: ^c.bool,
) -> bool {
	if at < 0 || at > text_len^ {
		return false
	}
	new_total := text_len^ + data_len
	if new_total > text_cap {
		batch_buffer_fail(why_buf, why_cap, why_len, ok)
		return false
	}
	tail := text_len^ - at
	if tail > 0 {
		libc.memmove(rawptr(&text[at + data_len]), rawptr(&text[at]), libc.size_t(tail))
	}
	if data_len > 0 {
		libc.memcpy(rawptr(&text[at]), rawptr(data), libc.size_t(data_len))
	}
	text_len^ = new_total
	return true
}

@(private = "file")
batch_block_vec4s :: proc(text: [^]u8, text_len: int, member: int, var: [^]u8, var_len: int) -> u32 {
	open := member + var_len
	if open >= text_len || text[open] != '[' {
		return 0
	}
	close := batch_find_sub(text, text_len, batch_lit("]"), 1, open + 1)
	if close == BATCH_NPOS {
		return 0
	}
	n := 0
	for p := open + 1; p < close; p += 1 {
		c := text[p]
		if c < '0' || c > '9' {
			return 0
		}
		n = n * 10 + int(c - '0')
	}
	if close == open + 1 {
		return 0
	}
	return u32(n)
}

@(private = "file")
batch_whitespace_only :: proc(text: [^]u8, text_len: int, from: int) -> bool {
	for p := from; p < text_len; p += 1 {
		c := text[p]
		if c != ' ' && c != '\t' && c != '\r' && c != '\n' {
			return false
		}
	}
	return true
}

@(private = "file")
batch_fmt_uniform_block :: proc(i: u32, buf: [^]u8, cap: int) -> int {
	prefix := batch_lit("uniformBlockVS")
	n := 0
	if !batch_write_bytes(buf, cap, &n, prefix, 14) {
		return 0
	}
	d: [4]u8
	dn := batch_u32_to_dec(i, &d[0], 4)
	if dn == 0 || !batch_write_bytes(buf, cap, &n, &d[0], dn) {
		return 0
	}
	return n
}

@(private = "file")
batch_fmt_uf_block :: proc(i: u32, buf: [^]u8, cap: int) -> int {
	prefix := batch_lit("uf_blockVS")
	n := 0
	if !batch_write_bytes(buf, cap, &n, prefix, 10) {
		return 0
	}
	d: [4]u8
	dn := batch_u32_to_dec(i, &d[0], 4)
	if dn == 0 || !batch_write_bytes(buf, cap, &n, &d[0], dn) {
		return 0
	}
	return n
}

@(private = "file")
batch_fail_msg :: proc(why_buf: [^]u8, why_cap: c.int, why_len: ^c.int, ok: ^c.bool, msg: [^]u8, msg_len: int) -> bool {
	batch_set_why(why_buf, why_cap, why_len, ok, msg, msg_len)
	return false
}

@(private = "file")
batch_rewrite_block :: proc(
	text: [^]u8,
	text_len: ^int,
	text_cap: int,
	i, pieces, vec4s: u32,
	why_buf: [^]u8,
	why_cap: c.int,
	why_len: ^c.int,
	ok: ^c.bool,
) -> bool {
	block: [32]u8
	block_len := batch_fmt_uniform_block(i, &block[0], 32)
	var: [32]u8
	var_len := batch_fmt_uf_block(i, &var[0], 32)
	if block_len == 0 || var_len == 0 {
		batch_buffer_fail(why_buf, why_cap, why_len, ok)
		return false
	}
	decl := batch_find_word(text, text_len^, &block[0], block_len, 0)
	if decl > text_len^ {
		tmp: [64]u8
		tn := 0
		if !batch_write_bytes(&tmp[0], 64, &tn, batch_lit("no declaration of "), 18) {
			batch_buffer_fail(why_buf, why_cap, why_len, ok)
			return false
		}
		if !batch_write_bytes(&tmp[0], 64, &tn, &block[0], block_len) {
			batch_buffer_fail(why_buf, why_cap, why_len, ok)
			return false
		}
		return batch_fail_msg(why_buf, why_cap, why_len, ok, &tmp[0], tn)
	}
	member := batch_find_word(text, text_len^, &var[0], var_len, decl)
	close_pat := batch_lit("};")
	close := batch_find_sub(text, text_len^, close_pat, 2, decl)
	if member > text_len^ || close == BATCH_NPOS || member > close {
		tmp: [64]u8
		tn := 0
		if !batch_write_bytes(&tmp[0], 64, &tn, batch_lit("unexpected layout of "), 21) {
			batch_buffer_fail(why_buf, why_cap, why_len, ok)
			return false
		}
		if !batch_write_bytes(&tmp[0], 64, &tn, &block[0], block_len) {
			batch_buffer_fail(why_buf, why_cap, why_len, ok)
			return false
		}
		return batch_fail_msg(why_buf, why_cap, why_len, ok, &tmp[0], tn)
	}
	vec4_pat := batch_lit("vec4")
	type_pos := batch_rfind_sub(text, text_len^, vec4_pat, 4, member)
	member_end := batch_find_sub(text, text_len^, batch_lit(";"), 1, member)
	if type_pos == BATCH_NPOS || type_pos < decl || member_end == BATCH_NPOS || member_end > close {
		tmp: [64]u8
		tn := 0
		if !batch_write_bytes(&tmp[0], 64, &tn, batch_lit("unexpected member of "), 21) {
			batch_buffer_fail(why_buf, why_cap, why_len, ok)
			return false
		}
		if !batch_write_bytes(&tmp[0], 64, &tn, &block[0], block_len) {
			batch_buffer_fail(why_buf, why_cap, why_len, ok)
			return false
		}
		return batch_fail_msg(why_buf, why_cap, why_len, ok, &tmp[0], tn)
	}
	rep: [128]u8
	rlen := batch_fmt_uf_block(i, &rep[0], 128)
	piece_suffix := batch_lit("_piece")
	if !batch_write_bytes(&rep[0], 128, &rlen, piece_suffix, 6) {
		batch_buffer_fail(why_buf, why_cap, why_len, ok)
		return false
	}
	if !batch_write_bytes(&rep[0], 128, &rlen, batch_lit(" "), 1) {
		batch_buffer_fail(why_buf, why_cap, why_len, ok)
		return false
	}
	vn := batch_fmt_uf_block(i, &rep[rlen], 128 - rlen)
	if vn == 0 {
		batch_buffer_fail(why_buf, why_cap, why_len, ok)
		return false
	}
	rlen += vn
	in_suffix := batch_lit("_in[")
	if !batch_write_bytes(&rep[0], 128, &rlen, in_suffix, 4) {
		batch_buffer_fail(why_buf, why_cap, why_len, ok)
		return false
	}
	pd: [4]u8
	pdn := batch_u32_to_dec(pieces, &pd[0], 4)
	if pdn == 0 || !batch_write_bytes(&rep[0], 128, &rlen, &pd[0], pdn) {
		batch_buffer_fail(why_buf, why_cap, why_len, ok)
		return false
	}
	if !batch_write_bytes(&rep[0], 128, &rlen, batch_lit("]"), 1) {
		batch_buffer_fail(why_buf, why_cap, why_len, ok)
		return false
	}
	if !batch_buf_replace(
		text,
		text_len,
		text_cap,
		type_pos,
		member_end - type_pos,
		&rep[0],
		rlen,
		why_buf,
		why_cap,
		why_len,
		ok,
	) {
		return false
	}
	close_now := batch_find_sub(text, text_len^, close_pat, 2, type_pos)
	if close_now == BATCH_NPOS {
		return false
	}
	def: [128]u8
	dlen := 0
	if !batch_write_bytes(&def[0], 128, &dlen, batch_lit("\n#define "), 9) {
		batch_buffer_fail(why_buf, why_cap, why_len, ok)
		return false
	}
	vn2 := batch_fmt_uf_block(i, &def[dlen], 128 - dlen)
	if vn2 == 0 {
		batch_buffer_fail(why_buf, why_cap, why_len, ok)
		return false
	}
	dlen += vn2
	mid := batch_lit(" ")
	if !batch_write_bytes(&def[0], 128, &dlen, mid, 1) {
		batch_buffer_fail(why_buf, why_cap, why_len, ok)
		return false
	}
	vn3 := batch_fmt_uf_block(i, &def[dlen], 128 - dlen)
	if vn3 == 0 {
		batch_buffer_fail(why_buf, why_cap, why_len, ok)
		return false
	}
	dlen += vn3
	tail := batch_lit("_in[gl_InstanceIndex].v\n")
	if !batch_write_bytes(&def[0], 128, &dlen, tail, 24) {
		batch_buffer_fail(why_buf, why_cap, why_len, ok)
		return false
	}
	if !batch_buf_insert(
		text,
		text_len,
		text_cap,
		close_now + 2,
		&def[0],
		dlen,
		why_buf,
		why_cap,
		why_len,
		ok,
	) {
		return false
	}
	line := batch_rfind_sub(text, text_len^, batch_lit("\n"), 1, decl)
	line_start := line == BATCH_NPOS ? 0 : line + 1
	struct_line: [128]u8
	slen := 0
	if !batch_write_bytes(&struct_line[0], 128, &slen, batch_lit("struct "), 7) {
		batch_buffer_fail(why_buf, why_cap, why_len, ok)
		return false
	}
	vn4 := batch_fmt_uf_block(i, &struct_line[slen], 128 - slen)
	if vn4 == 0 {
		batch_buffer_fail(why_buf, why_cap, why_len, ok)
		return false
	}
	slen += vn4
	if !batch_write_bytes(&struct_line[0], 128, &slen, piece_suffix, 6) {
		batch_buffer_fail(why_buf, why_cap, why_len, ok)
		return false
	}
	inner := batch_lit(" { vec4 v[")
	if !batch_write_bytes(&struct_line[0], 128, &slen, inner, 10) {
		batch_buffer_fail(why_buf, why_cap, why_len, ok)
		return false
	}
	vd: [4]u8
	vdn := batch_u32_to_dec(vec4s, &vd[0], 4)
	if vdn == 0 || !batch_write_bytes(&struct_line[0], 128, &slen, &vd[0], vdn) {
		batch_buffer_fail(why_buf, why_cap, why_len, ok)
		return false
	}
	if !batch_write_bytes(&struct_line[0], 128, &slen, batch_lit("]; };\n"), 6) {
		batch_buffer_fail(why_buf, why_cap, why_len, ok)
		return false
	}
	return batch_buf_insert(
		text,
		text_len,
		text_cap,
		line_start,
		&struct_line[0],
		slen,
		why_buf,
		why_cap,
		why_len,
		ok,
	)
}

@(private = "file")
batch_rewrite_support_block :: proc(
	text: [^]u8,
	text_len: ^int,
	text_cap: int,
	pieces: u32,
	why_buf: [^]u8,
	why_cap: c.int,
	why_len: ^c.int,
	ok: ^c.bool,
) -> bool {
	uf := batch_lit("ufBlock")
	decl := batch_find_word(text, text_len^, uf, 7, 0)
	if decl > text_len^ {
		return batch_fail_msg(
			why_buf,
			why_cap,
			why_len,
			ok,
			batch_lit("no support block"),
			16,
		)
	}
	open := batch_find_sub(text, text_len^, batch_lit("{"), 1, decl)
	close_pat := batch_lit("};")
	close := open == BATCH_NPOS ? BATCH_NPOS : batch_find_sub(text, text_len^, close_pat, 2, open)
	if close == BATCH_NPOS {
		return batch_fail_msg(
			why_buf,
			why_cap,
			why_len,
			ok,
			batch_lit("unexpected layout of the support block"),
			38,
		)
	}
	body_start := open + 1
	body_len := close - body_start
	members: [8192]u8
	members_len := 0
	defines: [8192]u8
	defines_len := 0
	pos := body_start
	uniform := batch_lit("uniform")
	for pos < close {
		end := batch_find_sub(text, text_len^, batch_lit(";"), 1, pos)
		if end == BATCH_NPOS {
			if !batch_whitespace_only(text, text_len^, pos) {
				return batch_fail_msg(
					why_buf,
					why_cap,
					why_len,
					ok,
					batch_lit("a support block member without ;"),
					32,
				)
			}
			break
		}
		member: [512]u8
		mlen := end - pos
		if mlen > 512 {
			batch_buffer_fail(why_buf, why_cap, why_len, ok)
			return false
		}
		if mlen > 0 {
			libc.memcpy(rawptr(&member[0]), rawptr(&text[pos]), libc.size_t(mlen))
		}
		pos = end + 1
		qual := batch_find_word(&member[0], mlen, uniform, 7, 0)
		if qual <= mlen {
			tail_len := mlen - (qual + 7)
			if qual + 7 < mlen {
				libc.memmove(rawptr(&member[qual]), rawptr(&member[qual + 7]), libc.size_t(tail_len))
			}
			mlen -= 7
		}
		limit := batch_find_sub(&member[0], mlen, batch_lit("["), 1, 0)
		if limit == BATCH_NPOS {
			limit = mlen
		}
		name_end := limit
		for name_end > 0 && !batch_ident_char(member[name_end - 1]) {
			name_end -= 1
		}
		name_start := name_end
		for name_start > 0 && batch_ident_char(member[name_start - 1]) {
			name_start -= 1
		}
		if name_start == name_end {
			return batch_fail_msg(
				why_buf,
				why_cap,
				why_len,
				ok,
				batch_lit("a support block member without a name"),
				37,
			)
		}
		if !batch_write_bytes(&members[0], 8192, &members_len, &member[0], mlen) {
			batch_buffer_fail(why_buf, why_cap, why_len, ok)
			return false
		}
		if !batch_write_bytes(&members[0], 8192, &members_len, batch_lit(";"), 1) {
			batch_buffer_fail(why_buf, why_cap, why_len, ok)
			return false
		}
		if !batch_write_bytes(&defines[0], 8192, &defines_len, batch_lit("#define "), 8) {
			batch_buffer_fail(why_buf, why_cap, why_len, ok)
			return false
		}
		name_len := name_end - name_start
		if !batch_write_bytes(&defines[0], 8192, &defines_len, &member[name_start], name_len) {
			batch_buffer_fail(why_buf, why_cap, why_len, ok)
			return false
		}
		def_mid := batch_lit(" ufBlock_in[gl_InstanceIndex].")
		if !batch_write_bytes(&defines[0], 8192, &defines_len, def_mid, 30) {
			batch_buffer_fail(why_buf, why_cap, why_len, ok)
			return false
		}
		if !batch_write_bytes(&defines[0], 8192, &defines_len, &member[name_start], name_len) {
			batch_buffer_fail(why_buf, why_cap, why_len, ok)
			return false
		}
		if !batch_write_bytes(&defines[0], 8192, &defines_len, batch_lit("\n"), 1) {
			batch_buffer_fail(why_buf, why_cap, why_len, ok)
			return false
		}
	}
	if defines_len == 0 {
		return batch_fail_msg(
			why_buf,
			why_cap,
			why_len,
			ok,
			batch_lit("an empty support block"),
			22,
		)
	}
	rep: [8192]u8
	rlen := 0
	if !batch_write_bytes(&rep[0], 8192, &rlen, batch_lit("\nufBlock_piece ufBlock_in["), 26) {
		batch_buffer_fail(why_buf, why_cap, why_len, ok)
		return false
	}
	pd: [4]u8
	pdn := batch_u32_to_dec(pieces, &pd[0], 4)
	if pdn == 0 || !batch_write_bytes(&rep[0], 8192, &rlen, &pd[0], pdn) {
		batch_buffer_fail(why_buf, why_cap, why_len, ok)
		return false
	}
	if !batch_write_bytes(&rep[0], 8192, &rlen, batch_lit("];\n};\n"), 6) {
		batch_buffer_fail(why_buf, why_cap, why_len, ok)
		return false
	}
	if !batch_write_bytes(&rep[0], 8192, &rlen, &defines[0], defines_len) {
		batch_buffer_fail(why_buf, why_cap, why_len, ok)
		return false
	}
	old_len := close - open + 1
	if !batch_buf_replace(
		text,
		text_len,
		text_cap,
		open + 1,
		old_len,
		&rep[0],
		rlen,
		why_buf,
		why_cap,
		why_len,
		ok,
	) {
		return false
	}
	line := batch_rfind_sub(text, text_len^, batch_lit("\n"), 1, decl)
	line_start := line == BATCH_NPOS ? 0 : line + 1
	struct_line: [8192]u8
	slen := 0
	if !batch_write_bytes(&struct_line[0], 8192, &slen, batch_lit("struct ufBlock_piece {"), 22) {
		batch_buffer_fail(why_buf, why_cap, why_len, ok)
		return false
	}
	if !batch_write_bytes(&struct_line[0], 8192, &slen, &members[0], members_len) {
		batch_buffer_fail(why_buf, why_cap, why_len, ok)
		return false
	}
	if !batch_write_bytes(&struct_line[0], 8192, &slen, batch_lit("\n};\n"), 4) {
		batch_buffer_fail(why_buf, why_cap, why_len, ok)
		return false
	}
	return batch_buf_insert(
		text,
		text_len,
		text_cap,
		line_start,
		&struct_line[0],
		slen,
		why_buf,
		why_cap,
		why_len,
		ok,
	)
}

@(export)
gfx_batch_rewrite :: proc(
	glsl: [^]u8,
	glsl_len: c.int,
	blocks: u32,
	support: c.bool,
	support_bytes: u32,
	max_range: u32,
	out_buf: [^]u8,
	out_cap: c.int,
	out_len: ^c.int,
	why_buf: [^]u8,
	why_cap: c.int,
	why_len: ^c.int,
	ok: ^c.bool,
	pieces: ^u32,
	vec4s: [^]u32,
) {
	if out_buf == nil ||
	   out_len == nil ||
	   ok == nil ||
	   pieces == nil ||
	   vec4s == nil ||
	   (glsl_len > 0 && glsl == nil) {
		return
	}
	cap := int(out_cap)
	if int(glsl_len) < 0 || int(glsl_len) > cap {
		batch_buffer_fail(why_buf, why_cap, why_len, ok)
		return
	}
	text_len := int(glsl_len)
	if text_len > 0 {
		libc.memcpy(out_buf, glsl, libc.size_t(text_len))
	}
	instance_def := batch_lit("#define gl_InstanceID gl_InstanceIndex")
	define_pos := batch_find_sub(out_buf, text_len, instance_def, 38, 0)
	if define_pos != BATCH_NPOS {
		repl := batch_lit("#define gl_InstanceID 0")
		if !batch_buf_replace(
			out_buf,
			&text_len,
			cap,
			define_pos,
			38,
			repl,
			23,
			why_buf,
			why_cap,
			why_len,
			ok,
		) {
			return
		}
	} else {
		iid := batch_lit("gl_InstanceID")
		iix := batch_lit("gl_InstanceIndex")
		if batch_find_word(out_buf, text_len, iid, 13, 0) <= text_len ||
		   batch_find_word(out_buf, text_len, iix, 16, 0) <= text_len {
			batch_fail_msg(
				why_buf,
				why_cap,
				why_len,
				ok,
				batch_lit("the instance ID used without the translator's define"),
				52,
			)
			return
		}
	}
	largest: u32 = 0
	for i in 0 ..= 15 {
		vec4s[i] = 0
		if ((blocks >> u32(i)) & 1) == 0 {
			continue
		}
		block: [32]u8
		block_len := batch_fmt_uniform_block(u32(i), &block[0], 32)
		var: [32]u8
		var_len := batch_fmt_uf_block(u32(i), &var[0], 32)
		decl := batch_find_word(out_buf, text_len, &block[0], block_len, 0)
		member := decl > text_len ? text_len + 1 : batch_find_word(out_buf, text_len, &var[0], var_len, decl)
		if member > text_len {
			prefix := batch_lit("no declaration of ")
			n := 18
			tmp: [48]u8
			tn := 0
			if !batch_write_bytes(&tmp[0], 48, &tn, prefix, 18) {
				batch_buffer_fail(why_buf, why_cap, why_len, ok)
				return
			}
			if !batch_write_bytes(&tmp[0], 48, &tn, &block[0], block_len) {
				batch_buffer_fail(why_buf, why_cap, why_len, ok)
				return
			}
			batch_fail_msg(why_buf, why_cap, why_len, ok, &tmp[0], tn)
			return
		}
		v := batch_block_vec4s(out_buf, text_len, member, &var[0], var_len)
		vec4s[i] = v
		if v == 0 {
			prefix := batch_lit("no array size for ")
			tmp: [48]u8
			tn := 0
			if !batch_write_bytes(&tmp[0], 48, &tn, prefix, 18) {
				batch_buffer_fail(why_buf, why_cap, why_len, ok)
				return
			}
			if !batch_write_bytes(&tmp[0], 48, &tn, &block[0], block_len) {
				batch_buffer_fail(why_buf, why_cap, why_len, ok)
				return
			}
			batch_fail_msg(why_buf, why_cap, why_len, ok, &tmp[0], tn)
			return
		}
		if v > largest {
			largest = v
		}
	}
	largest_bytes := largest * 16
	if support {
		if support_bytes == 0 || (support_bytes % 16) != 0 {
			batch_fail_msg(
				why_buf,
				why_cap,
				why_len,
				ok,
				batch_lit("the support block's size"),
				24,
			)
			return
		}
		if support_bytes > largest_bytes {
			largest_bytes = support_bytes
		}
	}
	pieces_val: u32 = BATCH_K_MAX_PIECES
	if largest_bytes != 0 {
		from_range := max_range / largest_bytes
		if from_range < BATCH_K_MAX_PIECES {
			pieces_val = from_range
		}
	}
	if pieces_val < 2 {
		batch_fail_msg(
			why_buf,
			why_cap,
			why_len,
			ok,
			batch_lit("a batched block too large for two pieces"),
			40,
		)
		return
	}
	for i in 0 ..= 15 {
		if ((blocks >> u32(i)) & 1) == 0 {
			continue
		}
		if !batch_rewrite_block(
			out_buf,
			&text_len,
			cap,
			u32(i),
			pieces_val,
			vec4s[i],
			why_buf,
			why_cap,
			why_len,
			ok,
		) {
			return
		}
	}
	if support {
		if !batch_rewrite_support_block(out_buf, &text_len, cap, pieces_val, why_buf, why_cap, why_len, ok) {
			return
		}
	}
	out_len^ = c.int(text_len)
	pieces^ = pieces_val
	ok^ = true
	if why_len != nil && why_buf != nil && why_cap > 0 {
		why_len^ = 0
	}
}
