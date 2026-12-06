import vosk
import pyaudio
import json
import os

# Path to the Vosk model. We'll use a small English model.
# Download from: https://alphacephei.com/vosk/models
# and unpack to a folder named "model" in the stt directory.
MODEL_PATH = os.path.join(os.path.dirname(__file__), "model")

def main():
    # Check if model exists
    if not os.path.exists(MODEL_PATH):
        print(f"Error: Vosk model not found at {MODEL_PATH}")
        print("Please download a Vosk model (e.g., vosk-model-small-en-us-0.15) and extract it to the 'stt/model' folder.")
        return

    # Initialize Vosk recognizer
    try:
        model = vosk.Model(MODEL_PATH)
    except Exception as e:
        print(f"Error loading model: {e}")
        return

    recognizer = vosk.KaldiRecognizer(model, 16000)  # 16kHz sample rate

    # Initialize PyAudio
    try:
        p = pyaudio.PyAudio()
        stream = p.open(
            format=pyaudio.paInt16,
            channels=1,
            rate=16000,
            input=True,
            frames_per_buffer=8192
        )
        stream.start_stream()
    except Exception as e:
        print(f"Error initializing audio: {e}")
        return

    print("Listening... (Speak into your microphone)")
    print("Press Ctrl+C to stop.")

    try:
        while True:
            data = stream.read(4096, exception_on_overflow=False)
            if recognizer.AcceptWaveform(data):
                result = recognizer.Result()
                try:
                    result_json = json.loads(result)
                    text = result_json.get('text', '')
                    if text:
                        print(f"You said: {text}")
                except json.JSONDecodeError as e:
                    print(f"Error parsing JSON: {e}")
            else:
                # Partial results (optional, uncomment if desired)
                # partial = recognizer.PartialResult()
                # print(f"Partial: {partial}", end='\r')
                pass
    except KeyboardInterrupt:
        print("\nStopping...")
    finally:
        stream.stop_stream()
        stream.close()
        p.terminate()

if __name__ == "__main__":
    main()