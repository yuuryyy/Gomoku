ARGS := $(wordlist 2,$(words $(MAKECMDGOALS)),$(MAKECMDGOALS))

commit:
	@if [ -z "$(ARGS)" ]; then echo "Error: Missing commit message. Usage: make commit 'your message'"; exit 1; fi
	cp .env .env.example || true
	git add .
	git status
	@printf "Do you want to commit? [y/N] " && read ans && [ $${ans:-N} = y ]
	git commit -m "$(ARGS)"

push: commit
	@printf "Do you want to push? [y/N] " && read ans && [ $${ans:-N} = y ]
	git push

.PHONY: push commit