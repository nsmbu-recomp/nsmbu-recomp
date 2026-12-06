package host

import "core:c"

@(default_calling_convention = "c")
foreign {
	gx2_block_relevant :: proc(index, reg, shadow: u32) -> c.int ---
}

@(export)
gx2_restore :: proc(regs, shadow: [^]u32, blocks: [^]u32, nblocks, block_words, total_words: c.int, changed, fail: ^c.int) {
	if fail != nil {
		fail^ = 0
	}
	if changed != nil {
		changed^ = 0
	}
	if fail == nil || changed == nil || regs == nil || shadow == nil || block_words <= 0 || total_words <= 0 || nblocks < 0 || nblocks > 1024 || (nblocks > 0 && blocks == nil) {
		if fail != nil {
			fail^ = 1
		}
		return
	}
	shader := false
	for bi in 0 ..< int(nblocks) {
		first := int(blocks[bi]) * int(block_words)
		if first < 0 || first >= int(total_words) {
			fail^ = 1
			return
		}
		n := int(block_words)
		room := int(total_words) - first
		if n > room {
			n = room
		}
		same := true
		for i in 0 ..< n {
			if regs[first + i] != shadow[first + i] {
				same = false
				break
			}
		}
		if same {
			continue
		}
		if !shader {
			for i in 0 ..< n {
				at := first + i
				if regs[at] != shadow[at] && gx2_block_relevant(u32(at), regs[at], shadow[at]) != 0 {
					shader = true
					break
				}
			}
		}
		for i in 0 ..< n {
			regs[first + i] = shadow[first + i]
		}
	}
	hit := shader
	changed^ = 1 if hit else 0
}

@(export)
gx2_touch :: proc(touched: [^]u8, nblocks, first, count, block_words, total: c.int, out_ids: [^]u32, out_n, fail: ^c.int) {
	if fail != nil {
		fail^ = 0
	}
	if out_n != nil {
		out_n^ = 0
	}
	if fail == nil || out_n == nil || out_ids == nil || nblocks < 0 || nblocks > 1024 || block_words <= 0 || total <= 0 || (nblocks > 0 && touched == nil) {
		if fail != nil {
			fail^ = 1
		}
		return
	}
	if count <= 0 || first < 0 || first >= total || count > total - first {
		return
	}
	b0 := int(first) / int(block_words)
	b1 := (int(first) + int(count) - 1) / int(block_words)
	if b0 < 0 || b1 < 0 || b1 >= int(nblocks) {
		fail^ = 1
		return
	}
	if b0 == b1 && touched[b0] != 0 {
		return
	}
	n := 0
	for b in b0 ..= b1 {
		if touched[b] != 0 {
			continue
		}
		out_ids[n] = u32(b)
		n += 1
	}
	out_n^ = c.int(n)
}

@(export)
gx2_include :: proc(words: [^]u32, nwords: c.int, touched: [^]u8, nblocks, block_words: c.int, out_ids: [^]u32, out_n, fail: ^c.int) {
	if fail != nil {
		fail^ = 0
	}
	if out_n != nil {
		out_n^ = 0
	}
	if fail == nil || out_n == nil || out_ids == nil || words == nil || nwords <= 0 || nwords > 65536 || nblocks < 0 || nblocks > 1024 || block_words <= 0 || (nblocks > 0 && touched == nil) {
		if fail != nil {
			fail^ = 1
		}
		return
	}
	seen := [1024]u8{}
	for i in 0 ..< int(nblocks) {
		seen[i] = touched[i]
	}
	n := 0
	for i in 0 ..< int(nwords) {
		if words[i] == 0 {
			continue
		}
		b := i / int(block_words)
		if b < 0 || b >= int(nblocks) {
			fail^ = 1
			return
		}
		if seen[b] != 0 {
			continue
		}
		seen[b] = 1
		out_ids[n] = u32(b)
		n += 1
	}
	out_n^ = c.int(n)
}
