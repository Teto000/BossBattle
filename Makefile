# Web 版のビルドと確認用サーバー(手順は docs/build.md の Web 節を参照)
#   make web    ビルド(build/web が無ければ設定も作る)
#   make serve  http://localhost:8080/BossBattle.html?autostart で配信(Ctrl-C で停止)
#   make run    ビルドしてから配信
SHELL := /bin/bash
# EMSDK_PYTHON は Python 3.10 以上のパス(環境に合わせる)
EMSDK_PYTHON ?= /opt/homebrew/bin/python3.12
EMSDK_ENV    ?= $(HOME)/emsdk/emsdk_env.sh
PORT         ?= 8080

# emsdk の環境変数は make の1行ごとのシェルに残らないため、毎回 source する
EMSDK = export EMSDK_PYTHON=$(EMSDK_PYTHON); source $(EMSDK_ENV) >/dev/null

.PHONY: web serve run

web:
	$(EMSDK); [ -f build/web/CMakeCache.txt ] || emcmake cmake -S . -B build/web -DCMAKE_BUILD_TYPE=Release
	$(EMSDK); cmake --build build/web

serve:
	@echo "http://localhost:$(PORT)/BossBattle.html?autostart"
	cd build/web && python3 -m http.server $(PORT)

run: web serve
