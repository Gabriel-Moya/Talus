# Talus derivation, version 1

| Version | Status | Date | Change |
|---|---|---|---|
| 1 | draft | 2026-12-30 | first version |

While version 1 is a draft, anything in this document may change.

---

This document defines how Talus turns dice rolls into a BIP39 mnemonic. Two implementations that follow it give the same words for the same rolls.

Sections 1 to 8 and Appendix A are the specification. Any other appendix is informative.

The words MUST, MUST NOT and MAY have the meanings given in [RFC 2119](https://www.rfc-editor.org/rfc/rfc2119).

## 1. Scope

The derivation starts with a list of dice rolls and ends with a mnemonic of 12 or 24 English words.

It does not cover:

- Turning the mnemonic into a binary seed (PBKDF2), passphrases, keys or addresses, which are the wallet's job
- How a device collects rolls, displays words or clears its memory

## 2. Conventions

- A byte is 8 bits. Values that start with `0x` are hexadecimal.
- Bits are read from the most significant to the least significant. The first bit of a byte string is the most significant bit of its first byte.
- `SHA-256(x)` is the 32-byte digest of the byte string `x`, as defined in [FIPS 180-4](https://csrc.nist.gov/pubs/fips/180-4/upd1/final).
- `a || b` is `a` followed by `b`.

## 3. Parameters

The number of rolls selects the length of the mnemonic. No other number of rolls is valid.

| Rolls | Words | Entropy | Checksum | Total |
|---|---|---|---|---|
| 50 | 12 | 16 bytes (128 bits) | 4 bits | 132 bits |
| 99 | 24 | 32 bytes (256 bits) | 8 bits | 264 bits |

An implementation MUST support both.

## 4. Input

The input is the **roll string** `R`: the results of a six-sided die, in the order they were entered.

Each roll is one byte, the ASCII code of its digit:

| Roll | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|
| Byte | `0x31` | `0x32` | `0x33` | `0x34` | `0x35` | `0x36` |

`R` is therefore exactly 50 or 99 bytes long. It contains no separators, spaces, line endings, terminating zero byte or length prefix.

`R` is the only input. The derivation MUST NOT use anything else, such as random numbers, the time or a device identifier.

## 5. Derivation
1. **Digest.** `D = SHA-256(R)`.
2. **Entropy.** For 50 rolls, `E` is the first 16 bytes of `D`. For 99 rolls, `E` is all 32 bytes of `D`.
3. **Checksum.** `C` is the first 4 bits (50 rolls) or the first 8 bits (99 rolls) of `SHA-256(E)`. The hash is taken over `E`, not over `R`.
4. **Indices.** Split the bits of `E || C`, from the first bit, into groups of 11. There are 12 or 24 groups and no bits left over. Read each group as an unsigned integer from 0 to 2047, most significant bit first.
5. **Words.** Replace each index with the word at that position in the word list, keeping the order.

Zero bits at the start of `E` are significant and MUST be kept.

### Word list

The word list is the BIP39 English list, [english.txt](https://github.com/bitcoin/bips/blob/master/bip-0039/english.txt). It has 2048 words, one per line. The first line is index 0 ('abandon') and the last is index 2047 ('zoo').

The SHA-256 of that file is:

```text
2f5eed53a4727b4bf8880d8f3f199efc90e58503646d9ff8eff3a2ed3b24dbda
```

## 6. Output
The output is the words in order, in lowercase, separated by one space (`0x20`), with nothing before the first word or after the last.

An interface MAY display the words differently, for example numbered or split across screens. Comparisons between implementations use the form above.

## 7. Invalid input

An implementation MUST reject a roll string if:

- Its length is not 50 or 99 bytes, or
- Any byte is outside `0x31` to `0x36`.

When it rejects a roll string, it MUST NOT output any words. It MUST NOT trim, pad, shorten, reorder or correct the input to make it valid.

Every other roll string is valid and MUST be accepted, including repeated faces and obvious patterns. An interface MAY warn the user about them.

An interface that reads rolls from a file or a terminal is responsible for removing the line ending before it calls the derivation.

## 8. Conformance

An implementation conforms to this version if it:

- Gives the output defined here for every valid roll string
- Rejects every invalid roll string
- Uses no input other than the roll string

Passing the test vectors in Appendix A is required, but does not prove conformance.

---

## Appendix A. Test vectors

> [!WARNING]
> These rolls are public. Never use them for a real wallet.

### A.1 Repeated face, 12 words

```text
rolls     11111111111111111111111111111111111111111111111111
digest    3dac51a65ec9fcfc409a1b5f1defe92ba723843118ea511971ab46b36859495f
entropy   3dac51a65ec9fcfc409a1b5f1defe92b
checksum  1110
indices   493 788 844 1516 1278 1009 19 539 760 1915 2002 702
words     diet glad hat rural panther lawsuit act drop gallery urge where fit
```

### A.2 Order of rolls, 12 words

```text
rolls     12345612345612345612345612345612345612345612345612
digest    ee72ae915a4e6ea7ccbeb8e5e5eecef29a1d0d90f053183726a424b6d3b07325
entropy   ee72ae915a4e6ea7ccbeb8e5e5eecef2
checksum  1111
indices   1907 1195 1314 1444 1847 671 407 1720 1839 379 1437 1839
words     unveil nice picture region tragic fault cream strike tourist control recipe tourist
```

### A.3 Entropy with leading zeros, 12 words

```text
rolls     62354345444645654642444263536446664441652431536616
digest    0000ded299852f3b1c52d89437394ecb17c84176d7bf4a3332106f106cf72a6b
entropy   0000ded299852f3b1c52d89437394ecb
checksum  1010
indices   0 55 1445 408 663 1260 906 728 1185 1486 669 1210
words     abandon alone regret credit fancy outside image force neither right father nuclear
```

### A.4 24 words

```text
rolls     655152231316521321611331544441236164664431121534415633526456254462245546236542364246312613322234612
digest    51531761ec7a738946e0b9f46bb11320a695495430e345c14f01ad8b3b898a6d
entropy   51531761ec7a738946e0b9f46bb11320a695495430e345c14f01ad8b3b898a6d
checksum  10000110
indices   650 1221 1731 1735 1337 1573 220 185 1955 748 550 522 842 1317 646 227 558 83 1539 728 1437 1574 333 1414
words     eyebrow obvious such suggest poet seven breeze blame virtual frown dynamic donor harsh pigeon express broccoli easy apology scatter force recipe shadow claim radio
```

### A.5 Invalid input

Each of these MUST be rejected.

| Input | Reason |
|---|---|
| empty | length is 0 |
| `1` repeated 49 times | length is 49 |
| `1` repeated 51 times | length is 51 |
| `1` repeated 98 times | length is 98 |
| `1` repeated 100 times | length is 100 |
| `1` repeated 49 times, then `0` | `0x30` is out of range |
| `1` repeated 49 times, then `7` | `0x37` is out of range |
| `1` repeated 49 times, then a line feed | `0x0a` is out of range |
| the A.1 rolls, then a line feed | length is 51 |
| 50 bytes of value `0x01` | `0x01` is out of range |

## Appendix B. Finding a mistake

If your result for A.2 is wrong, look for it here.

| Your words | Likely cause |
|---|---|
| `desk fetch rare ... draw` | a line feed was hashed with the rolls |
| `female earn initial ... start` | a terminating zero byte was hashed with the rolls |
| `high enjoy trend ... palm` | the bytes `0x01` to `0x06` were hashed instead of ASCII digits |
| `hurdle thrive profit ... finish` | the rolls were hashed in reverse order |
| `lend faint bleak ... thrive` | the hexadecimal text of the digest was hashed again |
| `old trick goddess ... engage` | the last 16 bytes of the digest were used, not the first 16 |
| `unveil nice picture ... total` | the checksum was taken from the digest `D`, not from `SHA-256(E)` |
| `unveil nice picture ... tonight` | the last 4 bits of the first checksum byte were used, not the first 4 |

If A.2 is right and A.3 is wrong, the entropy probably lost its leading zeros when it was converted to an integer.

## Appendix C. Security notes

- **The roll string is as secret as the mnemonic.** Anyone who has it can repeat this derivation.
- **All the entropy comes from the dice.** Fair dice give at most 129.2 bits for 50 rolls and 255.9 bits for 99. Biased dice give less, and hashing does not add any back.
- **Order matters when you throw several dice at once.** Decide how to read them before throwing, such as left to right. Sorting the results by value throws away entropy.
- **A matching result has limits.** It shows that the words came from the rolls. It does not show that the dice were fair or that no copy was kept.

## Appendix D. Compatibility

[SeedSigner](https://github.com/SeedSigner/seedsigner) and [Krux](https://github.com/selfcustody/krux) use the same derivation for 50 and 99 rolls of a six-sided die. A.2 comes from SeedSigner's test suite, and A.4 from its dice verification guide.

## Appendix E. Versions

Once version 1 is frozen, a change that alters any output, or alters which inputs are valid, requires a new version. Corrections that only clarify the text are listed in the table at the top.
