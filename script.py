#!/usr/bin/env python3
"""
Image to Hex Converter for Tetris Game
Converts 320x240 images to RGB565 hex format matching tetris_images.c style
"""

from PIL import Image
import os

def rgb888_to_rgb565(r, g, b):
    """Convert RGB888 (24-bit) to RGB565 (16-bit) format"""
    # Convert 8-bit values to 5-bit (red), 6-bit (green), 5-bit (blue)
    r565 = (r >> 3) & 0x1F  # 5 bits for red
    g565 = (g >> 2) & 0x3F  # 6 bits for green  
    b565 = (b >> 3) & 0x1F  # 5 bits for blue
    
    # Pack into 16-bit value: RRRRRGGGGGGBBBBB
    rgb565 = (r565 << 11) | (g565 << 5) | b565
    return rgb565

def convert_image_to_hex(image_path, output_path, array_name):
    """Convert image to hex array format"""
    try:
        # Open and validate image
        img = Image.open(image_path)
        width, height = img.size
        
        print(f"Processing image: {image_path}")
        print(f"Image size: {width}x{height}")
        
        if width != 320 or height != 240:
            print(f"Warning: Expected 320x240, got {width}x{height}")
            # You can choose to resize or continue
            # img = img.resize((320, 240))
        
        # Convert to RGB if necessary
        if img.mode != 'RGB':
            img = img.convert('RGB')
        
        # Get pixel data
        pixels = img.load()
        hex_data = []
        
        print("Converting pixels to RGB565...")
        
        # Process each pixel
        for y in range(height):
            for x in range(width):
                r, g, b = pixels[x, y]
                rgb565 = rgb888_to_rgb565(r, g, b)
                hex_data.append(f"0x{rgb565:04x}")
        
        # Write to output file
        with open(output_path, 'w') as f:
            f.write(f"// Generated hex data for {os.path.basename(image_path)}\n")
            f.write(f"// Size: {width}x{height} pixels\n")
            f.write(f"// Format: RGB565 (16-bit)\n\n")
            f.write(f"const uint16_t {array_name}[] = {{\n")
            
            # Write hex values, 16 per line
            for i in range(0, len(hex_data), 16):
                line_data = hex_data[i:i+16]
                f.write("    ")
                f.write(", ".join(line_data))
                if i + 16 < len(hex_data):
                    f.write(",")
                f.write("\n")
            
            f.write("};\n")
        
        print(f"Successfully converted to: {output_path}")
        print(f"Array name: {array_name}")
        print(f"Total pixels: {len(hex_data)}")
        
    except Exception as e:
        print(f"Error converting image: {e}")

def main():
    # Configuration
    images_folder = "images"
    
    # Check if images folder exists
    if not os.path.exists(images_folder):
        print(f"Images folder '{images_folder}' not found!")
        return
    
    # Find all image files in the images folder
    supported_formats = ['.png', '.jpg', '.jpeg', '.bmp', '.gif']
    image_files = []
    
    for file in os.listdir(images_folder):
        if any(file.lower().endswith(fmt) for fmt in supported_formats):
            image_files.append(file)
    
    if not image_files:
        print("No supported image files found in images folder!")
        print(f"Supported formats: {', '.join(supported_formats)}")
        return
    
    print(f"Found {len(image_files)} image file(s):")
    for i, file in enumerate(image_files):
        print(f"{i+1}. {file}")
    
    # Process each image
    for image_file in image_files:
        image_path = os.path.join(images_folder, image_file)
        
        # Generate array name from filename
        base_name = os.path.splitext(image_file)[0]
        array_name = base_name.replace('-', '_').replace(' ', '_')
        
        # Output file path
        output_file = f"{base_name}_hex.txt"
        output_path = os.path.join(images_folder, output_file)
        
        print(f"\n--- Converting {image_file} ---")
        convert_image_to_hex(image_path, output_path, array_name)

if __name__ == "__main__":
    main()