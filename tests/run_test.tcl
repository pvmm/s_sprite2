# Run sprite2_test ROM in openMSX and capture debugdevice output.

set outdir [expr {[info exists ::env(OUTDIR)] ? $::env(OUTDIR) : "/tmp/opencode/s_sprite2-test"}]
file mkdir $outdir
set logfile [file join $outdir debug.txt]

# debugdevice extension must be loaded (-ext debugdevice).
if {[catch {set ::debugdevice_output $logfile}]} {
	catch {set {Debug Device output} $logfile}
}

# Fallback: also try the known property name.
catch {set {Debug Device output} $logfile}

proc finish_test {} {
	global logfile
	if {[file exists $logfile]} {
		set f [open $logfile r]
		set data [read $f]
		close $f
		puts "---- DEBUG OUTPUT ----"
		puts $data
		puts "----------------------"
		if {[string match {*SPRITE2_TEST_END PASS*} $data]} {
			puts "RESULT: PASS"
			exit 0
		}
		if {[string match {*SPRITE2_TEST_END FAIL*} $data]} {
			puts "RESULT: FAIL"
			exit 1
		}
	}
	puts "RESULT: FAIL (no test end marker)"
	exit 1
}

after time 6 finish_test
