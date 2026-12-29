#!/bin/bash
cd "$(dirname "$0")" || exit 1
bash ./build-mac.sh install
result=$?
printf '\nPress Return to close.\n'
read -r
exit "$result"
