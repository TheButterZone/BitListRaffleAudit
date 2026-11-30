### BitListRaffleAudit

```
make clean
make
./raffle_audit
```

BitListRaffleAudit

Usage:

  `./raffle_audit --participants FILE --verify HASH`

  `./raffle_audit --participants FILE --analyze`

  `./raffle_audit --participants FILE --verify HASH --analyze`

Options:

```
  --participants FILE   One participant per line

  --verify HASH         Reproduce a raffle from a 64-char block hash

  --analyze             Exhaustively test all 2^32 seeds

  --help                Display this help
```

## Test example:
`./raffle_audit --participants test_participants.txt --verify 00000000000000000001c06ea254f586aa8976278188c11fbc4231b19aa6a8de --analyze`

Loaded 5 participants from test_participants.txt

BLOCK HASH: 00000000000000000001c06ea254f586aa8976278188c11fbc4231b19aa6a8de

32-BIT SEED: 9aa6a8de

FULL SHUFFLED RESULTS:

1. David

2. Bob

3. Charlie

4. Eve

5. Alice

PARTICIPANTS: 5

SEEDS: 4294967296

Testing every possible 32-bit seed...

Progress: 6.25%

Progress: 12.50%

Progress: 18.75%

Progress: 25.00%

Progress: 31.25%

Progress: 37.50%

Progress: 43.75%

Progress: 50.00%

Progress: 56.25%

Progress: 62.50%

Progress: 68.75%

Progress: 75.00%

Progress: 81.25%

Progress: 87.50%

Progress: 93.75%

EXHAUSTIVE DISTRIBUTION RESULTS

Place  Participant                Winning Seeds  Probability    Deviation

1      Alice                          858795292   19.995386%   -0.023070%

2      Bob                            859126595   20.003100%   +0.015499%

3      Charlie                        859051608   20.001354%   +0.006769%

4      David                          858993884   20.000010%   +0.000049%

5      Eve                            858999917   20.000150%   +0.000752%

Expected seeds per participant: 858993459.20

Total seeds examined: 4294967296

# Independent JavaScript reference implementation cross-check:

`node verify.js`

or paste the contents into https://playcode.io/javascript-template

Result:

(5) ["David", "Bob", "Charlie", "Eve", "...]

0:"David"

1:"Bob"

2:"Charlie"

3:"Eve"

4:"Alice"