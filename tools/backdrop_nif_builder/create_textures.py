"""Generate the two original constant textures; requires Pillow. No source images."""
from pathlib import Path
from PIL import Image
root=Path(__file__).resolve().parents[2]/'Textures/OutfitGallery/Backdrop'
root.mkdir(parents=True,exist_ok=True)
Image.new('RGBA',(16,16),(128,128,128,255)).save(root/'Grey.dds')
Image.new('RGBA',(16,16),(128,128,255,0)).save(root/'Flat_n.dds')

# Original constant colour variants, intentionally subdued for studio lighting.
Image.new("RGBA",(16,16),(24,24,24,255)).save(root/"Black.dds")
Image.new("RGBA",(16,16),(238,170,178,255)).save(root/"Pink.dds")

Image.new("RGBA",(16,16),(224,224,224,255)).save(root/"White.dds")

# Immutable RGB666 palette for custom colour: one mip, no compression. Material
# UV scale zero and a texel-centre offset select one entry on wall and floor.
palette=Image.new('RGBA',(512,512))
palette.putdata([(round(((i>>12)&63)*255/63),round(((i>>6)&63)*255/63),
                  round((i&63)*255/63),255) for i in range(64**3)])
palette.save(root/'Custom.dds')
