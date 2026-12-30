# Talus

**Don't trust, recompute.**

Talus turns dice rolls into a BIP39 seed phrase, and does nothing else. It has no random number generator: your dice are the only source of entropy, so the same rolls always give the same words. You can repeat the calculation on any other machine and check the result.

> [!WARNING]
> Early development, not audited. Do not use Talus for a wallet that will hold real funds.

## Why

A wallet that generates your seed internally asks you to believe that its random number generator works. You can't tell by looking, because a weak generator and a good one both show you plausible words.

This has already gone wrong. In 2026, Coinkite [disclosed](https://blog.coinkite.com/entropy-technical-backgrounder) that COLDCARD firmware had been creating seeds with a non-cryptographic software generator instead of the chip's hardware one since March 2021. The correct code was in the firmware, but seed generation was calling a different function. Coinkite did not consider seeds made with at least 50 private dice rolls to be at risk from that flaw.

Other devices accept dice as an option. In Talus, dice are the only way in. It also doesn't sign transactions: it generates a seed, shows it to you, and leaves the rest to the wallet you already use.

## How it works

1. Roll a six-sided die 50 times for 12 words, or 99 times for 24.
2. Write the rolls as the digits `1` to `6`, in order, with no separators and no line break.
3. Hash that text with SHA-256.
4. Use the hash as BIP39 entropy: the first 16 bytes for 12 words, all 32 bytes for 24.
5. Add the BIP39 checksum, split the bits into groups of 11, and look each group up in the English word list.

| Words | Rolls | Entropy with fair dice |
|---|---|---|
| 12 | 50 | 129.2 bits |
| 24 | 99 | 255.9 bits|

[SeedSigner](https://github.com/SeedSigner/seedsigner) and [Krux](https://github.com/selfcustody/krux) use the same convention, so all three can be checked against each other. 99 rolls fall just short of 256 bits, which makes no practical difference.

## Check it yourself

> [!NOTE]
> Because the rolls are hashed with `SHA-256` (a one-way function), nobody can find dice rolls that produce a zeroed entropy seed (`abandon abandon ... about`). Instead, you can verify your implementation using 50 rolls of `1`:

* **Rolls (50 × `1`):**
  ```text
  11111111111111111111111111111111111111111111111111
  ```
* **SHA-256 Digest:**
  ```text
  3dac51a65ec9fcfc409a1b5f1defe92ba723843118ea511971ab46b36859495f
  ```
* **12-Word Entropy (first 16 bytes):**
  ```text
  3dac51a65ec9fcfc409a1b5f1defe92b
  ```
* **Resulting BIP39 Mnemonic:**
  ```text
  diet glad hat rural panther lawsuit act drop gallery urge where fit
  ```

You can check the digest in a terminal:

```bash
# Linux
printf '11111111111111111111111111111111111111111111111111' | sha256sum

# macOS
printf '11111111111111111111111111111111111111111111111111' | shasum -a 256
```
> [!Note]
> Use `printf`, not `echo`: `echo` adds a line break, which changes the digest.

> [!WARNING]
> Never use public test vectors or predictable sequences to store real funds.

### What a match proves

If the words match, they came from your rolls and from nothing else. A match does not prove that your dice are fair, or that the machine you used kept no copy.

### Your rolls are your seed

Anyone who has the list of rolls can rebuild the words. Protect that list like a seed backup, or destroy it.

Practice with throwaway rolls on any computer. Check real rolls only on a computer that is offline and will be wiped afterwards.

## Non-goals

These are permanent decisions, not missing features. Talus will never have:

- An internal source of randomness, not even as an option
- BIP39 passphrase
- Shamir, Seed XOR or any other way of splitting a secret
- Persistent storage of rolls or seeds
- Connectivity, including data over USB
- Address derivation or xpub display
- Firmware updates in the field

## Status

- [ ] `SPEC.md`: the exact derivation, versioned and frozen
- [ ] `core/`: SHA-256, BIP39 and dice input in portable C, with no dependencies
- [ ] Test suite and command-line tool for running the core on a PC
- [ ] Python reference implementation, compared with the core on random inputs
- [ ] A second implementation, written by someone else from the spec alone
- [ ] Hardware and firmware

No hardware has been chosen yet. The core doesn't depend on any, so that decision can wait.

## Why the crypto is written by hand

I'm writing SHA-256 and BIP39 from the published standards ([FIPS 180-4](https://csrc.nist.gov/pubs/fips/180-4/upd1/final) and [BIP39](https://github.com/bitcoin/bips/blob/master/bip-0039.mediawiki)) to learn how they work, and to keep the code small enough for one person to read in full.

Writing your own crypto is usually a bad idea. What makes it reasonable here is that every result can be compared with independent tools such as `sha256sum`, so a wrong answer is visible.

## The name

The talus is the ankle bone. In Latin, *talus* was also the name of a game piece made from that bone in sheep and goats, and thrown like a die. It could land on four sides, [marked 1, 3, 4 and 6](https://penelope.uchicago.edu/Thayer/E/Roman/Texts/secondary/SMIGRA*/Talus.html).

The randomness was in the throw, where everyone at the table could see it. Talus keeps it there.

This project is not related to Talus Network, the AI agent platform, and it has no token.

## Contributing

Issues, test vectors and independent implementations of the derivation are welcome. I'm not accepting pull requests for `core/` for now, because writing it myself is part of the point.

## License

[MIT](LICENSE)
