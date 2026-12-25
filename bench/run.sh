#!/bin/zsh
# run.sh launches|idle|play ROUNDS OUT NAME=PROGRAM...: measures each app alone, in another order every round.
# `play` also needs DEVICE, the device the app plays on, and ALBUM, the uri of an album. See play.py.
cd "$(dirname $0)"; what=$1; rounds=$2; out=$3; shift 3; apps=($@)
for r in {1..$rounds}; do for a in $apps; do
  case $what in
    launches) got=$(./bench launch 10 ${a#*=});;
    idle) got=$(./bench watch 30 30 -- ${a#*=});;
    play)
      ./bench watch 30 30 -- ${a#*=} > one.txt & sleep 6; python3 play.py start "$DEVICE" "$ALBUM"; sleep 16
      sound=$(./audio | cut -d' ' -f2- | tr -d ' ' | tr '\n' ' '); wait; got="$(cat one.txt) sound=${sound% }";;
  esac
  echo "$what $r ${a%%=*} $got" >> $out; sleep 2
done; apps=($apps[2,-1] $apps[1]); done
