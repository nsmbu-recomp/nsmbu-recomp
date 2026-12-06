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
