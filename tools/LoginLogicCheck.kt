// Login-logic native check: the base Digests implementation (the exact
// code the login path hashes passwords with) compiled for linuxX64.
// Expected values are the published RFC 1321 / FIPS 180-4 constants
// copied from linkpoint-base DigestsTest — none produced by the code
// under test. Also checks the "$1$"+MD5 password-hash shape from
// LoginClient.hashPassword (re-implemented here ONLY as the two-line
// formula "$1$" + md5Hex, because Login.kt itself cannot compile
// standalone here: it needs kotlinx-datetime/coroutines klibs, which
// are not cached on this VM and cannot be downloaded at the disk floor).
import app.linkpoint.core.digest.Digests

fun check(name: String, actual: String, expected: String): Boolean {
    val ok = actual == expected
    println("${if (ok) "PASS" else "FAIL"} $name: $actual")
    if (!ok) println("  expected: $expected")
    return ok
}

fun main() {
    var ok = true
    // RFC 1321 MD5 suite (DigestsTest.md5MatchesRfc1321TestSuite)
    ok = check("md5 empty", Digests.md5Hex(""), "d41d8cd98f00b204e9800998ecf8427e") && ok
    ok = check("md5 a", Digests.md5Hex("a"), "0cc175b9c0f1b6a831c399e269772661") && ok
    ok = check("md5 abc", Digests.md5Hex("abc"), "900150983cd24fb0d6963f7d28e17f72") && ok
    ok = check("md5 message digest", Digests.md5Hex("message digest"), "f96b697d7cb7938d525a2f31aaf161d0") && ok
    ok = check("md5 alphabet", Digests.md5Hex("abcdefghijklmnopqrstuvwxyz"), "c3fcd3d76192e4007dfb496cca67e13b") && ok
    ok = check("md5 alnum62", Digests.md5Hex("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789"), "d174ab98d277d9f5a5611c2c9f419d9f") && ok
    ok = check("md5 1234567890x8", Digests.md5Hex("1234567890".repeat(8)), "57edf4a22be3c955ac49da2e2107b67a") && ok
    // RFC 1321 million-'a' (DigestsTest.md5MatchesRfc1321MillionA)
    val millionA = ByteArray(1_000_000) { 'a'.code.toByte() }
    ok = check("md5 million-a", with(Digests) { md5(millionA).toHex() }, "7707d6ae4e027c70eea2a935c2296f21") && ok
    // FIPS 180-4 SHA-256 examples (DigestsTest.sha256MatchesFips1804Examples)
    ok = check("sha256 empty", Digests.sha256Hex(""), "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855") && ok
    ok = check("sha256 abc", Digests.sha256Hex("abc"), "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad") && ok
    ok = check("sha256 56-char", Digests.sha256Hex("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq"), "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1") && ok
    // Login password-hash shape: "$1$" + MD5 hex. Cross-check the MD5
    // half against the system md5sum value for the same input, run
    // separately (see docs/VERIFICATION.md): md5("password") =
    // 5f4dcc3b5aa765d61d8327deb882cf99, so the hashed password is
    // "$1$5f4dcc3b5aa765d61d8327deb882cf99".
    val hashed = "\$1\$" + Digests.md5Hex("password")
    ok = check("login hash shape", hashed, "\$1\$5f4dcc3b5aa765d61d8327deb882cf99") && ok
    println(if (ok) "ALL CHECKS PASSED" else "CHECKS FAILED")
    if (!ok) kotlin.system.exitProcess(1)
}
