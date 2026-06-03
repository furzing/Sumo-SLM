#!/usr/bin/env python3
"""
Fine-tune SmolLM-135M for Sumo Robot Expertise
Optimized for Kaggle T4 x2 GPUs with 8-bit quantization
"""

# Install required packages (for Kaggle)
import subprocess
import sys

def install_packages():
    """Install required packages"""
    packages = ["peft", "bitsandbytes", "accelerate"]
    for package in packages:
        try:
            subprocess.check_call([sys.executable, "-m", "pip", "install", package])
            print(f"✅ {package} installed successfully")
        except subprocess.CalledProcessError:
            print(f"⚠️  Failed to install {package}")

# Install packages
install_packages()

import json
import torch
from transformers import (
    AutoTokenizer, 
    AutoModelForCausalLM, 
    TrainingArguments,
    Trainer,
    DataCollatorForLanguageModeling,
    BitsAndBytesConfig
)
from datasets import Dataset
from peft import LoraConfig, get_peft_model, TaskType, PeftModel
import os
from datetime import datetime

def load_training_data():
    """Load the smol expert training data"""
    training_data = []
    
    with open("smol_training_data.jsonl", 'r') as f:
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
        max_length=512,
        return_tensors="pt"
    )

def setup_model_and_tokenizer():
    """Setup model and tokenizer for fine-tuning with 8-bit quantization"""
    model_name = "HuggingFaceTB/SmolLM-135M"
    
    print(f"🔄 Loading model: {model_name}")
    
    # 4-bit quantization configuration for T4 GPUs
    quantization_config = BitsAndBytesConfig(
        load_in_4bit=True,
        bnb_4bit_quant_type="nf4",
        bnb_4bit_compute_dtype=torch.float16,
        bnb_4bit_use_double_quant=True
    )
    
    tokenizer = AutoTokenizer.from_pretrained(model_name)
    model = AutoModelForCausalLM.from_pretrained(
        model_name, 
        quantization_config=quantization_config,
        device_map="auto"
    )
    
    # Add padding token if not exists
    if tokenizer.pad_token is None:
        tokenizer.pad_token = tokenizer.eos_token
    
    print(f"✅ Model loaded with 4-bit quantization: {model.num_parameters():,} parameters")
    return model, tokenizer

def setup_lora_config():
    """Setup LoRA configuration for efficient fine-tuning"""
    lora_config = LoraConfig(
        task_type=TaskType.CAUSAL_LM,
        inference_mode=False,
        r=16,  # Higher rank for T4 GPUs
        lora_alpha=32,  # Scaling parameter
        lora_dropout=0.1,
        target_modules=["q_proj", "v_proj", "k_proj", "o_proj", "gate_proj", "up_proj", "down_proj"]
    )
    
    print("🔧 LoRA configuration:")
    print(f"   - Rank: {lora_config.r}")
    print(f"   - Alpha: {lora_config.lora_alpha}")
    print(f"   - Dropout: {lora_config.lora_dropout}")
    print(f"   - Target modules: {lora_config.target_modules}")
    
    return lora_config

def create_training_arguments():
    """Create optimized training arguments for T4 x2 GPUs"""
    return TrainingArguments(
        output_dir="./smol_sumo_expert_lora",
        overwrite_output_dir=True,
        num_train_epochs=3,
        per_device_train_batch_size=6,  # Larger batch for 4 bit quantization
        per_device_eval_batch_size=6,
        warmup_steps=100,
        learning_rate=2e-4,  # Higher learning rate for LoRA
        weight_decay=0.01,
        logging_dir="./logs",
        logging_steps=50,
        save_steps=500,
        save_total_limit=3,
        prediction_loss_only=True,
        remove_unused_columns=False,
        dataloader_pin_memory=True,
        fp16=True,  # Use mixed precision
        gradient_accumulation_steps=1,  # Lower accumulation for 4-bit quantization
        max_grad_norm=1.0,
        lr_scheduler_type="cosine",
        report_to=None,  # Disable wandb
        optim="adamw_torch",
        save_strategy="steps",
        eval_strategy="no",
        dataloader_num_workers=4,  # Use multiple workers
    )

def fine_tune_model():
    """Fine-tune the SmolLM model with LoRA adapters"""
    print("🧠 FINE-TUNING SMOLM-135M WITH LORA FOR SUMO ROBOT EXPERTISE")
    print("=" * 70)
    
    # Load training data
    training_data = load_training_data()
    dataset = prepare_dataset(training_data)
    
    # Setup model and tokenizer
    model, tokenizer = setup_model_and_tokenizer()
    
    # Setup LoRA
    lora_config = setup_lora_config()
    model = get_peft_model(model, lora_config)
    
    # Print trainable parameters
    model.print_trainable_parameters()
    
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
        processing_class=tokenizer,
    )
    

    
    # Start training
    start_time = datetime.now()
    trainer.train()
    end_time = datetime.now()
    
    training_time = (end_time - start_time).total_seconds()
    print(f"✅ LoRA fine-tuning completed in {training_time:.1f} seconds")
    
    # Save the LoRA adapters
    print("💾 Saving LoRA adapters...")
    trainer.save_model()
    tokenizer.save_pretrained("./smol_sumo_expert_lora")
    
    print("🎉 SmolLM Sumo Expert LoRA Model Ready!")
    print("📁 LoRA adapters saved to: ./smol_sumo_expert_lora/")
    
    return "./smol_sumo_expert_lora"

def test_fine_tuned_model(model_path):
    """Test the fine-tuned LoRA model"""
    print("\n🧪 TESTING FINE-TUNED SMOLM LORA MODEL")
    print("=" * 50)
    
    # Load base model
    base_model_name = "HuggingFaceTB/SmolLM-135M"
    tokenizer = AutoTokenizer.from_pretrained(model_path)
    
    # Load base model with quantization
    quantization_config = BitsAndBytesConfig(
        load_in_4bit=True,
        bnb_4bit_quant_type="nf4",
        bnb_4bit_compute_dtype=torch.float16,
        bnb_4bit_use_double_quant=True
    )
    
    base_model = AutoModelForCausalLM.from_pretrained(
        base_model_name,
        quantization_config=quantization_config,
        device_map="auto"
    )
    
    # Load LoRA adapters
    model = PeftModel.from_pretrained(base_model, model_path)
    
    # Test scenarios
    test_scenarios = [
        {
            "name": "Front Opponent",
            "input": "IR: [1.0, 0.0, 0.0, 0.0, 0.0], Edge: [0.1, 0.2, 0.1, 0.2], IMU: {'gyro_z': 5, 'accel_x': 0.1, 'accel_y': 0.1}, Time: 45.2s",
            "expected": "AGGRESSIVE_ATTACK"
        },
        {
            "name": "Edge Detection",
            "input": "IR: [0.0, 0.0, 0.0, 0.0, 0.0], Edge: [0.9, 0.1, 0.1, 0.1], IMU: {'gyro_z': 2, 'accel_x': 0.1, 'accel_y': 0.1}, Time: 67.8s",
            "expected": "EMERGENCY_RETREAT"
        },
        {
            "name": "Being Pushed",
            "input": "IR: [1.0, 0.0, 0.0, 0.0, 0.0], Edge: [0.1, 0.2, 0.1, 0.2], IMU: {'gyro_z': 3, 'accel_x': 0.8, 'accel_y': 0.1}, Time: 123.4s",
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
                top_k=20,
                pad_token_id=tokenizer.eos_token_id
            )
        
        response = tokenizer.decode(outputs[0], skip_special_tokens=True)
        print(f"🤖 Response: {response}")
        print(f"✅ Expected: {test['expected']}")

if __name__ == "__main__":
    # Check if training data exists
    if not os.path.exists("smol_training_data.jsonl"):
        print("❌ Training data not found. Run create_smol_expert_dataset.py first.")
        exit(1)
    
    # Fine-tune the model
    model_path = fine_tune_model()
    
    # Test the model
    test_fine_tuned_model(model_path)
    
    print("\n🎯 SMOLM LORA FINE-TUNING COMPLETE!")
    print("🚀 Your sumo robot now has expert-level AI with SmolLM-135M + LoRA!")
    print("💡 Model uses 4-bit quantization for maximum efficiency!")