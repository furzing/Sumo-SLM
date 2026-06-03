# Use a pipeline as a high-level helper
from transformers import pipeline

pipe = pipeline("text-generation", model="nickypro/tinyllama-15M")     # Load model directly
from transformers import AutoTokenizer, AutoModelForCausalLM

tokenizer = AutoTokenizer.from_pretrained("nickypro/tinyllama-15M")
model = AutoModelForCausalLM.from_pretrained("nickypro/tinyllama-15M")

