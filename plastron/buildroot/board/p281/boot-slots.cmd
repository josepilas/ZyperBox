# The P281's boot.scr tail: board/zyperos/boot-slots.cmd's shape, the
# slots' boot every card shares, with this board's own device tree pick
# (boot-prelude.cmd says how zy_board chooses it). The R36S's tail
# (board/r36s/boot-slots.cmd) explains the lines; this one has no panel
# overlay (an HDMI display has no panel node) and no charge or jack words
# (a box has no battery and no jack).
if load ${devtype} ${devnum}:${distro_bootpart} ${kernel_addr_r} /${slot}/Image; then
	if load ${devtype} ${devnum}:${distro_bootpart} ${fdt_addr_r} /${slot}/${zy_dtb}; then
		setenv bootargs "root=${zy_root}${zy_part} ${zy_args} zyperos.slot=${slot} zyperos.trial=${trial} ${zy_theme}"
		echo "ZyperBox: slot ${slot}, root ${zy_root}${zy_part}, tree ${zy_dtb}"
		booti ${kernel_addr_r} - ${fdt_addr_r}
	else
		echo "ZyperBox: cannot load /${slot}/${zy_dtb}"
	fi
else
	echo "ZyperBox: cannot load /${slot}/Image"
fi
