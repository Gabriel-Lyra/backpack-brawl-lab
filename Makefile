CXX=g++ -std=c++17 -O3 -march=native -ffast-math -pthread
T=engine fight place items run league fill read coach profile
PORT?=8123
data:
	python3 tools/export.py; python3 tools/export.py mid; python3 tools/export.py max; python3 tools/econ.py
test:
	@for t in $(T); do $(CXX) tests/test_$$t.cpp -o /tmp/bb_$$t && /tmp/bb_$$t | grep -E "FAIL|checks"; done
exam:
	$(CXX) tests/exam_place.cpp -o /tmp/bb_exam && /tmp/bb_exam
fields:
	$(CXX) tools/evolve.cpp -o /tmp/bb_evolve && /tmp/bb_evolve 4 3 6 2500 && /tmp/bb_evolve 9 4 6 3000 && /tmp/bb_evolve 15 4 6 3500
plans:
	$(CXX) tools/plans.cpp -o /tmp/bb_plans && for h in 6 2 1 3 4 5; do /tmp/bb_plans $$h 18 6000 240; done
pool:
	$(CXX) tools/foes.cpp -o /tmp/bb_foes && /tmp/bb_foes
	$(CXX) tools/pool.cpp -o /tmp/bb_pool && /tmp/bb_pool 9 && /tmp/bb_pool 15
fill:
	$(CXX) tools/fill.cpp -o /tmp/bb_fill && /tmp/bb_fill $(or $(F),examples/storage.txt) $(or $(S),300) $(or $(HP),983)
rescore:
	$(CXX) tools/rescore.cpp -o /tmp/bb_rescore && /tmp/bb_rescore 400
web:
	python3 -m ziglang c++ -target wasm32-wasi -O3 -msimd128 -std=c++17 -fno-exceptions -mexec-model=reactor -Wl,--strip-all src/wasm.cpp -o data/bb.wasm
	python3 tools/page_data.py
serve:
	@echo "Sandbox: http://localhost:$(PORT)  (Ctrl+C to stop)"
	@python3 -m http.server $(PORT) --bind 127.0.0.1 -d page
.PHONY: pool fill data test exam fields plans rescore web serve
