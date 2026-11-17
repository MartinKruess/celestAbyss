"""Render small embedded report previews; originals are never changed."""
import base64
import io
import json
import sys
from PIL import Image, ImageOps

result={}
for filename in json.load(sys.stdin):
    with Image.open(filename) as image:
        preview=ImageOps.contain(image.convert('RGB'),(320,320))
        buffer=io.BytesIO()
        preview.save(buffer,format='JPEG',quality=85)
        result[filename]='data:image/jpeg;base64,'+base64.b64encode(buffer.getvalue()).decode('ascii')
json.dump(result,sys.stdout)
