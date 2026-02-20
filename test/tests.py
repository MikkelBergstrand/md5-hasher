import subprocess
import hashlib
import random

EXE_PATH = "../a.out"


def rand_string(n: int) -> str:
    """Generate a random string of length n"""

    ret = ""
    for _ in range(n):
        ret += chr(65+random.randint(0, 25))
    return ret

tests = [
    "",
    "The quick brown fox jumps over the lazy dog",
    "The quick brown fox jumps over the lazy dog.",
    "The quick brown fox jumps over the lazy dog The quick brown foxy",
    "The quick brown fox jumps over the lazy dog The quick brown foxxx",
    "The quick brown fox jumps over the lazy dog The quick brown foxxxx",
]

for i in range(1, 2000):
    tests.append(rand_string(i))

def test(candidate: str) -> bool:
    expected = hashlib.md5(candidate.encode()).hexdigest()
    result = subprocess.run([EXE_PATH], input=str.encode(candidate), capture_output=True)
    return result.stdout.decode() == expected

if __name__ == "__main__":
    for i, candidate in enumerate(tests):
        test_result = test(candidate)
        
        if test_result:
            print(f"#{i} PASSED")
        else:
            print(f"#{i} FAILED: \nCandidate: {candidate}\nLength: {len(candidate)}")
            exit(1)
        

