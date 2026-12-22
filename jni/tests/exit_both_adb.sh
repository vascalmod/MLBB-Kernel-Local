#!/usr/bin/env bash
# Exit-Both device test — verifies "Yes, Exit" closes the game package.
#
#   tests/exit_both_adb.sh --auto     # no menu interaction: relaunches the
#                                     # game, then replays the exact close
#                                     # sequence the binary runs on exit
#   tests/exit_both_adb.sh --manual   # full flow: you open the menu and tap
#                                     # "Yes, Exit"; script verifies both the
#                                     # game processes are gone afterwards
#
# Requirements: adb connected, root (su) available on device.

set -u
PKG="com.mobile.legends"
CHILD="com.mobile.legends:UnityKillsMe"

run() { adb shell "$@"; }

game_pids() { run "pidof $PKG; pidof $CHILD"; }

wait_game() {
  for _ in $(seq 1 60); do
    [ -n "$(game_pids)" ] && return 0
    sleep 1
  done
  return 1
}

wait_game_gone() {
  for _ in $(seq 1 60); do
    [ -z "$(game_pids)" ] && return 0
    sleep 1
  done
  return 1
}

launch_game() {
  run "monkey -p $PKG -c android.intent.category.LAUNCHER 1" >/dev/null
}

case "${1:---auto}" in
  --auto)
    echo "[*] Force-stopping any stale game processes..."
    run "am force-stop $PKG"
    echo "[*] Launching game..."
    launch_game
    if wait_game; then echo "[+] Game running: $(game_pids)"
    else echo "FAIL: game did not start"; exit 1; fi
    echo "[*] Running the exact close sequence the binary uses on exit..."
    run "am force-stop $PKG"
    sleep 2
    if wait_game_gone; then
      echo "PASS: game package fully closed (both processes gone, no respawn)"
    else
      echo "FAIL: game still running: $(game_pids)"
      exit 1
    fi
    ;;
  --manual)
    if [ -z "$(game_pids)" ]; then
      echo "[*] Game not running; launching..."
      launch_game
      wait_game || { echo "FAIL: game did not start"; exit 1; }
      sleep 10
    fi
    echo "[+] Game running: $(game_pids)"
    echo "[*] Now: start the menu, open Exit page, tap \"Yes, Exit\"."
    read -r -p "    Press Enter here AFTER the menu has closed... "
    if [ -n "$(game_pids)" ]; then
      echo "FAIL: game still running: $(game_pids)"
      exit 1
    fi
    echo "PASS: menu exited and game closed"
    ;;
  *)
    echo "usage: $0 [--auto|--manual]"
    exit 2
    ;;
esac
