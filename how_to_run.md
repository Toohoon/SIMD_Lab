```bash
# baseline mode
make clean
make MODE=baseline
make part2 MODE=baseline DEMO=dem1
make part2 MODE=baseline DEMO=dem2
make part3 MODE=baseline

# MMX mode
make clean
make MODE=mmx
make part2 MODE=mmx DEMO=dem1
make part2 MODE=mmx DEMO=dem2
make part3 MODE=mmx

# sse2 mode
make clean
make MODE=sse2
make part2 MODE=sse2 DEMO=dem1
make part2 MODE=sse2 DEMO=dem2
make part3 MODE=sse2

# avx mode
make clean
make MODE=avx
make part2 MODE=avx DEMO=dem1
make part2 MODE=avx DEMO=dem2
make part3 MODE=avx

```
所有的运行结果 都会在 `lab4.1/output`中


