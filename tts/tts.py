import pyttsx3

def main():
    print("V.O.I.D.-Link Text-to-Speech")
    print("Enter text to speak, or type 'exit' to quit.")
    print("-" * 40)

    try:
        while True:
            # Get input from user
            text = input("Enter text: ").strip()

            # Check for exit command
            if text.lower() in ['exit', 'quit', 'q']:
                # Create a fresh engine for exit message
                engine = pyttsx3.init()
                engine.setProperty('rate', 150)
                engine.say("Goodbye!")
                engine.runAndWait()
                engine.stop()
                print("Goodbye!")
                break

            # Skip empty input
            if not text:
                continue

            # Create a fresh engine for each speech (fixes the "only speaks once" issue)
            engine = pyttsx3.init()
            engine.setProperty('rate', 150)    # Speed of speech

            # Speak the text
            print("Speaking...")
            engine.say(text)
            engine.runAndWait()
            engine.stop()  # Clean up the engine after each use
            print("-" * 40)

    except KeyboardInterrupt:
        engine = pyttsx3.init()
        engine.setProperty('rate', 150)
        engine.say("Goodbye!")
        engine.runAndWait()
        engine.stop()
        print("\nGoodbye!")
    except Exception as e:
        print(f"An error occurred: {e}")

if __name__ == "__main__":
    main()