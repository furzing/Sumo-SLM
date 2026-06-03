# 🥋 Kaggle Setup Guide for SmolLM Sumo Robot AI

## Quick Start

1. **Upload to Kaggle**: Upload these files to a Kaggle notebook:
   - `fine_tune_smol_expert.py`
   - `smol_training_data.jsonl`
   - `create_smol_expert_dataset.py`

2. **Enable T4 x2 GPUs**: In Kaggle notebook settings, select "T4 x2" for GPU acceleration

3. **Run the fine-tuning**: Execute the notebook cells or run `python fine_tune_smol_expert.py`

## What You Get

- **SmolLM-135M** fine-tuned with LoRA adapters
- **4-bit quantization** for maximum efficiency
- **Expert sumo robot decision-making** capabilities
- **Trained on 2,300+ scenarios** covering all sumo robot situations

## Files Needed

### Core Files
- `fine_tune_smol_expert.py` - Main fine-tuning script
- `smol_training_data.jsonl` - Training dataset (2,300 examples)
- `create_smol_expert_dataset.py` - Dataset creation script

### Optional Files
- `smol_expert_server.py` - Server for inference
- `comprehensive_digital_test.py` - Test suite

## Expected Results

- **Training time**: 15-30 minutes on T4 x2
- **Model size**: ~135M parameters with LoRA adapters
- **Memory usage**: ~4GB VRAM with 4-bit quantization
- **Performance**: Expert-level sumo robot decision-making

## Output

After training, you'll get:
- `./smol_sumo_expert_lora/` - LoRA adapters directory
- Fine-tuned model ready for sumo robot deployment
- Test results showing expert decision-making

## Usage

```python
# Load the fine-tuned model
from peft import PeftModel
from transformers import AutoModelForCausalLM, AutoTokenizer, BitsAndBytesConfig

# Load base model with quantization
model = AutoModelForCausalLM.from_pretrained(
    "HuggingFaceTB/SmolLM-135M",
    quantization_config=BitsAndBytesConfig(
        load_in_4bit=True,
        bnb_4bit_quant_type="nf4",
        bnb_4bit_compute_dtype=torch.float16,
        bnb_4bit_use_double_quant=True
    ),
    device_map="auto"
)

# Load LoRA adapters
model = PeftModel.from_pretrained(model, "./smol_sumo_expert_lora")

# Use for sumo robot decisions
```

## Tips

- **GPU Memory**: T4 x2 provides ~30GB VRAM total
- **Batch Size**: Optimized for 4-bit quantization (batch_size=6)
- **Training**: Uses mixed precision (FP16) for speed
- **LoRA**: Only trains ~1% of parameters for efficiency
- **Quantization**: 4-bit NF4 for maximum memory efficiency

## Troubleshooting

- **Out of Memory**: Reduce batch size to 2
- **Slow Training**: Ensure T4 x2 GPUs are enabled
- **Import Errors**: Run the package installation cell first

## Next Steps

After fine-tuning:
1. Download the `smol_sumo_expert_lora/` folder
2. Use with your sumo robot AI server
3. Deploy for expert-level competition performance

🎯 **Result**: Your sumo robot will have expert-level AI decision-making capabilities!
