from check import reference, run
reference("detect", "clear")
reference("detect", "recover")
run("deadlock detect tests/deadlock/bank.txt", 1)
