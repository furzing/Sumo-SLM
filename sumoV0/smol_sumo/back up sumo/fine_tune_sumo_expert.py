#!/usr/bin/env python3
"""
Fine-tune TinyLama 15M for Sumo Robot Expertise
Optimized for 15M parameter model with focused training
"""

import json
import torch
from transformers import (
    AutoTokenizer, 
    AutoModelForCausalLM, 
    TrainingArguments, 
    Trainer,
    DataCollatorForLanguageModeling
)
from datasets import Dataset
import os
from datetime import datetime

def load_training_data():
    """Load the sumo expert training data"""
    training_data = []
    
    with open("sumo_training_data.jsonl", 'r') as f:
        for line in f:
            data = json.loads(line.strip())
            training_data.append(data)
    
    print(f"📊 Loaded {len(training_data)} training examples")
    return training_data

def prepare_dataset(training_data):
    """Prepare dataset for training"""
    texts = [item["text"] for item in training_data]
    
    # Create dataset
    dataset = Dataset.from_dict({"text": texts})
    
    print(f"📝 Prepared dataset with {len(dataset)} examples")
    return dataset

def tokenize_function(examples, tokenizer):
    """Tokenize the examples"""
    return tokenizer(
        examples["text"],
        truncation=True,
        padding=True,
        max_length=512,  # Shorter for 15M model
        return_tensors="pt"
    )

def setup_model_and_tokenizer():
    """Setup model and tokenizer for fine-tuning"""
    model_name = "nickypro/tinyllama-15M"
    
    print(f"🔄 Loading model: {model_name}")
    tokenizer = AutoTokenizer.from_pretrained(model_name)
    model = AutoModelForCausalLM.from_pretrained(model_name)
    
    # Add padding token if not exists
    if tokenizer.pad_token is None:
        tokenizer.pad_token = tokenizer.eos_token
    
    print(f"✅ Model loaded: {model.num_parameters():,} parameters")
    return model, tokenizer

def create_training_arguments():
    """Create optimized training arguments for 15M model"""
    return TrainingArguments(
        output_dir="./sumo_expert_model",
        overwrite_output_dir=True,
        num_train_epochs=3,  # Fewer epochs for 15M model
        per_device_train_batch_size=2,  # Smaller batch size
        per_device_eval_batch_size=2,
        warmup_steps=100,  # Fewer warmup steps
        learning_rate=5e-5,  # Lower learning rate
        weight_decay=0.01,
        logging_dir="./logs",
        logging_steps=50,
        save_steps=500,
        eval_steps=500,
        save_total_limit=2,  # Keep only 2 checkpoints
        prediction_loss_only=True,
        remove_unused_columns=False,
        dataloader_pin_memory=False,
        fp16=True,  # Use mixed precision
        gradient_accumulation_steps=4,  # Accumulate gradients
        max_grad_norm=1.0,  # Gradient clipping
        lr_scheduler_type="cosine",  # Cosine learning rate
        report_to=None,  # Disable wandb
    )

def fine_tune_model():
    """Fine-tune the model"""
    print("🤖 FINE-TUNING TINYLAMA 15M FOR SUMO ROBOT EXPERTISE")
    print("=" * 60)
    
    # Load training data
    training_data = load_training_data()
    dataset = prepare_dataset(training_data)
    
    # Setup model and tokenizer
    model, tokenizer = setup_model_and_tokenizer()
    
    # Tokenize dataset
    print("🔄 Tokenizing dataset...")
    tokenized_dataset = dataset.map(
        lambda examples: tokenize_function(examples, tokenizer),
        batched=True,
        remove_columns=dataset.column_names
    )
    
    # Create data collator
    data_collator = DataCollatorForLanguageModeling(
        tokenizer=tokenizer,
        mlm=False,  # Causal language modeling
    )
    
    # Create training arguments
    training_args = create_training_arguments()
    
    # Create trainer
    trainer = Trainer(
        model=model,
        args=training_args,
        train_dataset=tokenized_dataset,
        data_collator=data_collator,
        tokenizer=tokenizer,
    )
    
    print("🚀 Starting fine-tuning...")
    print(f"📊 Training on {len(tokenized_dataset)} examples")
    print(f"⏱️  Estimated time: 15-30 minutes")
    
    # Start training
    start_time = datetime.now()
    trainer.train()
    end_time = datetime.now()
    
    training_time = (end_time - start_time).total_seconds()
    print(f"✅ Fine-tuning completed in {training_time:.1f} seconds")
    
    # Save the fine-tuned model
    print("💾 Saving fine-tuned model...")
    trainer.save_model()
    tokenizer.save_pretrained("./sumo_expert_model")
    
    print("🎉 Sumo Expert Model Ready!")
    print("📁 Model saved to: ./sumo_expert_model/")
    
    return "./sumo_expert_model"

def test_fine_tuned_model(model_path):
    """Test the fine-tuned model"""
    print("\n🧪 TESTING FINE-TUNED MODEL")
    print("=" * 40)
    
    # Load fine-tuned model
    tokenizer = AutoTokenizer.from_pretrained(model_path)
    model = AutoModelForCausalLM.from_pretrained(model_path)
    
    # Test scenarios
    test_scenarios = [
        {
            "name": "Front Opponent",
            "input": "IR: [1.0, 0.0, 0.0, 0.0, 0.0], Edge: [0.1, 0.2, 0.1, 0.2], IMU: {'gyro_z': 5, 'accel_x': 0.1, 'accel_y': 0.1}",
            "expected": "AGGRESSIVE_ATTACK"
        },
        {
            "name": "Edge Detection",
            "input": "IR: [0.0, 0.0, 0.0, 0.0, 0.0], Edge: [0.9, 0.1, 0.1, 0.1], IMU: {'gyro_z': 2, 'accel_x': 0.1, 'accel_y': 0.1}",
            "expected": "EMERGENCY_RETREAT"
        },
        {
            "name": "Being Pushed",
            "input": "IR: [1.0, 0.0, 0.0, 0.0, 0.0], Edge: [0.1, 0.2, 0.1, 0.2], IMU: {'gyro_z': 3, 'accel_x': 0.8, 'accel_y': 0.1}",
            "expected": "TACTICAL_POSITIONING"
        }
    ]
    
    for test in test_scenarios:
        print(f"\n🔍 Testing: {test['name']}")
        print(f"📊 Input: {test['input']}")
        
        # Create prompt
        prompt = f"<|user|>\n{test['input']}\n<|assistant|>\n"
        
        # Generate response
        inputs = tokenizer(prompt, return_tensors="pt")
        with torch.no_grad():
            outputs = model.generate(
                **inputs,
                max_length=inputs.input_ids.shape[1] + 50,
                temperature=0.3,
                do_sample=True,
                top_p=0.9,
                top_k=50,
                pad_token_id=tokenizer.eos_token_id
            )
        
        response = tokenizer.decode(outputs[0], skip_special_tokens=True)
        print(f"🤖 Response: {response}")
        print(f"✅ Expected: {test['expected']}")

if __name__ == "__main__":
    # Check if training data exists
    if not os.path.exists("sumo_training_data.jsonl"):
        print("❌ Training data not found. Run create_sumo_expert_dataset.py first.")
        exit(1)
    
    # Fine-tune the model
    model_path = fine_tune_model()
    
    # Test the model
    test_fine_tuned_model(model_path)
    
    print("\n🎯 FINE-TUNING COMPLETE!")
    print("🚀 Your sumo robot now has expert-level AI!")
