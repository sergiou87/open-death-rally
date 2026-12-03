.PHONY: build-switch run-switch build-vita build-vita-diag run-vita send-vita vpksend-vita vita-log build-psp

build-switch:
	bash scripts/dev/build-switch.sh

run-switch:
	@if [ -z "$(SWITCH_IP)" ]; then \
		echo "Usage: make run-switch SWITCH_IP=<switch-ip>" >&2; \
		exit 2; \
	fi
	bash scripts/dev/run-switch.sh "$(SWITCH_IP)"

build-vita:
	bash scripts/dev/build-vita.sh

build-vita-diag:
	bash scripts/dev/build-vita.sh --diagnostics

run-vita:
	@if [ -z "$(VITA_IP)" ]; then \
		echo "Usage: make run-vita VITA_IP=<vita-ip>" >&2; \
		exit 2; \
	fi
	bash scripts/dev/run-vita.sh "$(VITA_IP)" launch

send-vita:
	@if [ -z "$(VITA_IP)" ]; then \
		echo "Usage: make send-vita VITA_IP=<vita-ip>" >&2; \
		exit 2; \
	fi
	bash scripts/dev/run-vita.sh "$(VITA_IP)" send

vpksend-vita:
	@if [ -z "$(VITA_IP)" ]; then \
		echo "Usage: make vpksend-vita VITA_IP=<vita-ip>" >&2; \
		exit 2; \
	fi
	bash scripts/dev/run-vita.sh "$(VITA_IP)" vpksend

vita-log:
	python3 scripts/dev/vita-log.py

build-psp:
	bash scripts/dev/build-psp.sh
