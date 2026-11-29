; By a Whisker!
; Stealth mini-game by mausimus and joker for MS-TRES DOS Game Jam 2026
; https://github.com/mausimus/dos2026
; MIT License

.model flat, watcom_c
.code

public ega_addr
public ega_ofs
public ega_fill
public ega_sprite
public ega_sprite_clip
public ega_set_color
public vga_set_color
public ega_string
public ega_string_wh
public ega_string_wh8
public ega_copy
public ega_read
public ega_write
public ega_shift2

extrn pages:dword

; palette to color reg mapping for 16 color modes
color_regs db 0x0, 0x1, 0x2, 0x3, 0x4, 0x5, 0x14, 0x7, 0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F

; __watcall register-passing calling convention:
; first four parameters from left to right: EAX, EDX, EBX, ECX; additional ones pushed onto the stack from right to left
; "If any of the arguments was pushed onto the stack, the called routine must pop those arguments off the stack in the "ret" instruction."
; "All used 80x86 registers must be saved on entry and restored on exit, except those used to pass arguments and return values"

; calculate screen pixel and bit address
; (u8 p, u16 x, u16 y)
ega_addr proc near
  ; page addr
  shl eax, 2
  add eax, offset pages
  mov eax, [eax]

  ; y*80
  shl ebx, 4
  add eax, ebx
  shl ebx, 2
  add eax, ebx

  ; x%8 -> ebx
  mov ebx, edx
  and ebx, 7

  ; x/8 -> eax
  shr edx, 3
  add eax, edx

  ret
ega_addr endp

; calculate screen pixel and bit offset
; (u16 x, u16 y)
ega_ofs proc near
  ; x/8 -> eax
  shr eax, 3

  ; y*80
  shl edx, 4
  add eax, edx
  shl edx, 2
  add eax, edx

  ret
ega_ofs endp

; (u32 dest, u16 w, u16 h, u8 v)
ega_fill proc near uses esi edi ecx
  mov edi, eax

  movzx eax, cl ; al - fill value
  cmp edx, 640
  je short FillWide
  
  ; esi: line loop counter
  mov esi, ebx ; esi = h

  ; ebx: dest step, to next line minus width of box
  mov ebx, 640
  sub ebx, edx
  shr ebx, 3 ; ebx = (640 - w) / 8
  
  xor ecx, ecx
LinesB:
  shr edx, 3
LineB:
  mov cl, dl
  rep stosb
  add edi, ebx
  dec esi
  jnz short LineB
  jmp short Done  

FillWide:
  test eax, eax
  jz short FillWideDo
  shl eax, 8
  mov al, cl
  shl eax, 8
  mov al, cl
  shl eax, 8
  mov al, cl
FillWideDo:
  shl ebx, 2
  mov ecx, ebx ; = height * 4
  shl ebx, 2
  add ecx, ebx ; + height * 16
  rep stosd ; height * 20dwords

Done:
  ret
ega_fill endp

; (u32 dest, u8 w, u8 h, u8 *data)
ega_sprite proc near uses esi edi
  mov esi, ecx
  mov edi, eax
   
  shr edx, 3 ; convert width to bytes

  ; ecx: dest step, to next line minus width of sprite
  mov ecx, 80
  mov eax, edx
  sub ecx, eax ; ecx = 80 - (w / 8)
Line:
  mov dh, dl ; dh: reset pixel counter
Pixel:
  lodsw ; load mask in ah and data in al

  ; optional optimization for transparent & opaque pixels
  ; save one vram read at the cost of some comparisons and jumps
  test ah, ah
  jz short WritePixel ; fully opaque (ah = 0)
  cmp ah, 0xff
  je short SkipPixel ; fully transparent

  ; apply mask
  and ah, byte ptr [edi] ; and original value with mask
  or al, ah ; or result with data
WritePixel:
  stosb ; *dest++ = ((org & m) | d);
NextPixel:
  dec dh
  jnz short Pixel ; next pixel until end of line
  add edi, ecx ; skip to next destination line
  dec ebx
  jnz short Line ; while (--h > 0);
  jmp short FinishSprite
SkipPixel:
  inc edi ; skip destination
  jmp short NextPixel
FinishSprite:
  ret
ega_sprite endp

; (u32 dest, u8 w, u8 h, u8 *data, u8 skip)
ega_sprite_clip proc near uses esi edi, in_addr: dword, in_w: dword, in_h: dword, in_data: dword, in_skip: dword
  mov esi, ecx
  mov edi, eax
   
  shr edx, 3 ; convert width to bytes

  ; ecx: dest step, to next line minus width of sprite
  mov ecx, 80
  mov eax, edx
  sub ecx, eax ; ecx = 80 - (w / 8)
LineClip:
  mov dh, dl ; dh: reset pixel counter
PixelClip:
  lodsw ; load mask in ah and data in al

  ; optional optimization for transparent & opaque pixels
  ; save one vram read at the cost of some comparisons and jumps
  test ah, ah
  jz short WritePixelClip ; fully opaque (ah = 0)
  cmp ah, 0xff
  je short SkipPixelClip ; fully transparent

  ; apply mask
  and ah, byte ptr [edi] ; and original value with mask
  or al, ah ; or result with data
WritePixelClip:
  stosb ; *dest++ = ((org & m) | d);
NextPixelClip:
  dec dh
  jnz short PixelClip ; next pixel until end of line
  add edi, ecx ; skip to next destination line
  add esi, in_skip  ; skip source if needed
  dec ebx
  jnz short LineClip ; while (--h > 0);
  jmp short FinishSpriteClip
SkipPixelClip:
  inc edi ; skip destination
  jmp short NextPixelClip
FinishSpriteClip:
  ret 4
ega_sprite_clip endp

; (u8 col, u8 val)
ega_set_color proc near uses bx
  mov bl, al
  mov bh, dl
  mov ax, 0x1000
  int 0x10
  ret
ega_set_color endp

; (u8 col, u32 bgr)
vga_set_color proc near uses ebx
  mov ebx, offset color_regs
  xlatb
  mov ebx, edx ; remember color

  mov dx, 0x03C8 ; index port
  out dx, al

  inc dx ; data port
  mov eax, ebx

  shr al, 2
  and al, 63
  out dx, al ; R
  shr eax, 8
  shr al, 2
  and al, 63
  out dx, al ; G
  shr eax, 8
  shr al, 2
  and al, 63
  out dx, al ; B
  
  ret
vga_set_color endp

char_shr_or macro
  lodsb
  shr al, cl
  or al, [edi]
  stosb
endm

char_shl_or macro
  lodsb
  shl al, cl
  or al, [edi]
  stosb
endm

; (u32 dest, u8 shift, char c, u8 *font)
ega_char proc near uses esi edi
  mov edi, eax

  xchg ecx, edx ; ecx = char, edx = font

  xor eax, eax
  mov al, bl
  shl eax, 3
  add edx, eax
  shl eax, 1
  add edx, eax ; chars are 24 bytes apart
  mov esi, edx

REPT 11
  char_shr_or
  add edi, 79
ENDM
  char_shr_or
  sub edi, 11 * 80

  ; right part
  ; retrieve char data offset
  mov esi, edx

  ; invert shift
  mov bl, 8
  sub bl, cl
  mov cl, bl

  ; when drawing string from the left, we don't need to OR right side
REPT 11
  char_shl_or
  add edi, 79
ENDM
  char_shl_or
  ret
ega_char endp

; (u32 dest, u8 shift, const char* c, u8 *font)
ega_string proc near uses esi edi, in_addr: dword, in_shift: dword, in_char: dword, in_font: dword
local curr_addr: dword,
      curr_shift: dword,
      start_addr: dword,
      start_shift: dword
  mov start_addr, eax ; address
  mov start_shift, edx ; shift
  mov curr_addr, eax
  mov curr_shift, edx
  mov esi, ebx ; string pointer
StringDoChar:
  movzx ebx, byte ptr [esi]
  cmp bl, 0
  jz short StringDone
  cmp bl, 10
  jz short StringNewLine
  cmp bl, 32
  je short StringSpace
  mov edi, ebx ; curr_char
  mov eax, curr_addr
  mov edx, curr_shift
  push ecx ; font ptr
  call ega_char
  pop ecx
StringLeftSide:
  mov eax, ecx
  add eax, 256 * 24 ; width table
  add eax, edi
  movzx edx, byte ptr [eax] ; edx is width
  cmp edx, 9
  jg short StringRightSide
StringNextChar:
  add edx, curr_shift ; edx is new shift with overflow potentially
  mov eax, edx
  and edx, 7 ; trim shift
  mov curr_shift, edx
  shr eax, 3 ; add overflow
  add curr_addr, eax
  inc esi
  jmp short StringDoChar

StringSpace:
  mov edx, 4 ; space width
  jmp short StringNextChar

StringRightSide:
  ; draw right side of character (width > 9)
  push edx
  mov eax, curr_addr
  inc eax ; shift 8 pixels right
  mov edx, curr_shift
  mov ebx, edi ; curr_char
  push ecx
  add ecx, 12 ; use right side font
  call ega_char
  pop ecx
  pop edx
  jmp short StringNextChar

StringNewLine:
  inc esi
  ; jump to next line
  mov eax, start_addr
  add eax, 80 * 12
  mov start_addr, eax
  mov curr_addr, eax
  mov eax, start_shift
  mov curr_shift, eax
  jmp short StringDoChar

StringDone:
  ret 0
ega_string endp

ega_string_wh8 proc near
  call ega_string_wh
  mov ax, word ptr [ebx]
  add ax, 7
  and ax, 111111111111000b ; round to 8
  mov word ptr [ebx], ax
  ret
ega_string_wh8 endp

; (const char* c, u8* font, u16* w, u16* h)
ega_string_wh proc near
local max_width: word,
      height: word
  push esi
  push ebx
  push ecx

  mov max_width, 0
  mov height, 0

  add edx, 256 * 24 ; width table
  mov ebx, edx ; for xlat
  mov esi, eax
  xor eax, eax
  xor ecx, ecx
StringWHChar:
  lodsb
  cmp al, 0
  jz short StringWHNewLine
  cmp al, 10
  jz short StringWHNewLine
  xlatb ; al = [ebx + al]
  add ecx, eax ; add width
  jmp short StringWHChar

StringWHNewLine:
  cmp cx, max_width
  jle short StringWHNextLine
  mov max_width, cx
StringWHNextLine:
  xor ecx, ecx
  add height, 12
  cmp al, 0
  jne short StringWHChar
StringWHDone:
  pop ecx
  pop ebx
  pop esi
  mov ax, max_width
  mov dx, height
  mov word ptr [ebx], ax
  mov word ptr [ecx], dx
  ret
ega_string_wh endp

; (u32 src, u32 dest, u16 w, u16 h)
ega_copy proc near uses esi edi
  mov esi, eax
  mov edi, edx

  cmp ebx, 640
  je short CopyWide

  shr ebx, 3 ; w /= 8
  mov eax, 80
  sub eax, ebx ; step
  mov edx, ecx ; height  
CopyLine:
  mov ecx, ebx ; width
  rep movsb
  add edi, eax
  add esi, eax
  dec edx ; height
  jnz short CopyLine
  jmp short CopyDone

CopyWide:
  shl ecx, 2
  mov edx, ecx ; = height * 4
  shl edx, 2
  add ecx, edx ; + height * 16
  rep movsd ; height * 20dwords

CopyDone:
  ret
ega_copy endp

; (u32 dest, u32 data, u16 width, u16 height)
ega_read proc near uses esi edi
  mov esi, eax
  mov edi, edx

  shr ebx, 3 ; w /= 8
  mov edx, 80
  sub edx, ebx ; edx = step
  mov eax, ecx
ReadLine:
  mov ecx, ebx ; width
  rep movsb
  add esi, edx
  dec eax
  jnz short ReadLine
  ret
ega_read endp

; (u32 dest, u32 data, u16 width, u16 height)
ega_write proc near uses esi edi
  mov esi, edx
  mov edi, eax

  shr ebx, 3 ; w /= 8
  mov edx, 80
  sub edx, ebx ; edx = step
  mov eax, ecx
WriteLine:
  mov ecx, ebx ; width
  rep movsb
  add edi, edx
  dec eax
  jnz short WriteLine
  ret
ega_write endp

; (u8 *src, u8 *dest, u8 shift, u16 count);
ega_shift proc near uses esi edi
  mov esi, eax
  mov edi, edx

  xchg ecx, ebx ; cl = shift, ebx - count
  mov ch, 8
  sub ch, cl ; ch = 8 - shift
  xor eax, eax

  mov al, 0xff
  shr al, cl
  mov dh, al; keep_bits
  
  dec ebx
  mov eax, ebx
  shl eax, 1
  mov dl, byte ptr [esi + eax]
  mov byte ptr [edi], dl
  mov byte ptr [edi + eax], dl
ShiftLoop:
  ; left bits
  mov dl, byte ptr [esi]
  mov al, dl
  shr al, cl
  mov ah, byte ptr [edi]
  neg dh
  and ah, dh
  or al, ah
  mov byte ptr [edi], al

  add edi, 2
  ; right bits
  xchg cl, ch
  shl dl, cl
  mov ah, byte ptr [edi]
  neg dh
  and ah, dh
  or dl, ah
  mov byte ptr [edi], dl

  xchg cl, ch
  add esi, 2
  dec ebx
  jnz short ShiftLoop
  ret
ega_shift endp

ega_shift2 proc near
  push eax
  push ebx
  push ecx
  push edx
  call ega_shift
  pop edx
  pop ecx
  pop ebx
  pop eax
  add eax, 1
  add edx, 1
  call ega_shift
  ret
ega_shift2 endp

end
