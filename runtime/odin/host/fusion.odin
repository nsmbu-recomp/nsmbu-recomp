package host

@(export)
motion_from_sdl :: proc(g, a: [^]f32, gyro_h, acc_h: [^]f32) {
	k_standard_gravity :: f32(9.80665)

	if g == nil || a == nil {
		if gyro_h != nil {
			gyro_h[0] = 0
			gyro_h[1] = 0
			gyro_h[2] = 0
		}
		if acc_h != nil {
			acc_h[0] = 0
			acc_h[1] = 0
			acc_h[2] = 0
		}
		return
	}

	gx := g[0]
	gy := -g[1]
	gz := -g[2]
	ax := -a[0] / k_standard_gravity
	ay := a[1] / k_standard_gravity
	az := a[2] / k_standard_gravity

	if gyro_h != nil {
		gyro_h[0] = gx
		gyro_h[1] = gy
		gyro_h[2] = gz
	}
	if acc_h != nil {
		acc_h[0] = ax
		acc_h[1] = ay
		acc_h[2] = az
	}
}

@(export)
motion_from_dsu :: proc(g, a, gyro_h, acc_h: [^]f32) {
	k :: f32(3.14159265358979 / 180)

	if g == nil || a == nil {
		if gyro_h != nil {
			gyro_h[0] = 0
			gyro_h[1] = 0
			gyro_h[2] = 0
		}
		if acc_h != nil {
			acc_h[0] = 0
			acc_h[1] = 0
			acc_h[2] = 0
		}
		return
	}

	if gyro_h != nil {
		gyro_h[0] = g[0] * k
		gyro_h[1] = g[1] * k
		gyro_h[2] = g[2] * k
	}
	if acc_h != nil {
		acc_h[0] = a[0]
		acc_h[1] = -a[1]
		acc_h[2] = -a[2]
	}
}