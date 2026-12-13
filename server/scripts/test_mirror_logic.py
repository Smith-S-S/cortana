from telegram_mirror import clean_text

def test_cleaning():
    test_cases = [
        ("Hello world", "Hello world"),
        ("/start", ""),
        ("Check this code: ```python\nprint('hi')\n```", "Check this code:"),
        ("Inline `code` works", "Inline works"),
        ("Bold *text* and _italic_", "Bold text and italic"),
        ("[Google](https://google.com)", "Google"),
        ("```\nmultiline\ncode\n```\nKeep this.", "Keep this."),
    ]
    
    for input_text, expected in test_cases:
        result = clean_text(input_text)
        assert result == expected, f"Failed: Input='{input_text}', Expected='{expected}', Got='{result}'"
        print(f"Passed: '{input_text}' -> '{result}'")

if __name__ == "__main__":
    test_cleaning()
