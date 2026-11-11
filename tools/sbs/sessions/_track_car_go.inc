# SELECT TRACK (0x80) default track -> car select (0x100) default car -> load (0x80000) -> race (0x400000)
press 0 0080
waitstate 80 2000
wait 30

press 0 0080
waitstate 100 2000
wait 60

press 0 0080

waitstate 400000 3000
