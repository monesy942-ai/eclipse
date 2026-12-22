// Eclipse do Julgamento - ASI para GTA SA 1.0 US (SA-MP). Compilar em 32 bits.
// F9 testa o efeito.
#include <windows.h>
#include <d3d9.h>
#include <math.h>

typedef HRESULT (WINAPI *EndScene_t)(IDirect3DDevice9*);
static EndScene_t oEndScene;
static DWORD inicio;                 // 0 = efeito parado
static bool contado[1024];
static const DWORD DURACAO = 4000;

struct V { float x, y, z, w; DWORD c; };
static IDirect3DDevice9* dev;
static float S;                      // escala (altura da tela / 1000)
static float A;                      // opacidade geral 0..1

static DWORD cor(DWORD c) { return (c & 0xFFFFFF) | (DWORD((c >> 24) * A) << 24); }

static void tri(float x1,float y1,float x2,float y2,float x3,float y3,DWORD c) {
    V v[3] = {{x1,y1,0,1,cor(c)},{x2,y2,0,1,cor(c)},{x3,y3,0,1,cor(c)}};
    dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, 1, v, sizeof(V));
}
static void ret(float x,float y,float w,float h,DWORD c) {
    tri(x,y, x+w,y, x,y+h, c);
    tri(x+w,y, x+w,y+h, x,y+h, c);
}
static void circ(float x,float y,float r,DWORD centro,DWORD borda) {
    V v[42];
    v[0] = {x,y,0,1,cor(centro)};
    for (int i = 0; i <= 40; i++) {
        float a = i * 6.2831853f / 40;
        v[i+1] = {x + cosf(a)*r, y + sinf(a)*r, 0, 1, cor(borda)};
    }
    dev->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 40, v, sizeof(V));
}
static float suave(float t) { t = t<0?0:t>1?1:t; return t*t*(3-2*t); }

static void sol(float x,float y,float t) {
    float r = 110*S*suave(t*2);
    circ(x,y,r*2.2f, 0xC020E0C0, 0x0020E0C0);
    for (int i = 0; i < 12; i++) {          // raios girando
        float a = i*0.5236f + t*2;
        tri(x+cosf(a-0.1f)*r, y+sinf(a-0.1f)*r, x+cosf(a+0.1f)*r, y+sinf(a+0.1f)*r,
            x+cosf(a)*r*1.9f, y+sinf(a)*r*1.9f, 0xA060FFE0);
    }
    circ(x,y,r, 0xFF000000, 0xFF06201C);
}
static void golem(float x,float base,float t) {
    float y = base + (1 - suave(t*1.8f))*500*S;     // sobe do chão
    DWORD p = 0xF03A3434, l = 0xFFFF6A10;
    ret(x-90*S, y-330*S, 180*S, 210*S, p);          // tronco
    ret(x-45*S, y-405*S,  90*S,  70*S, p);          // cabeça
    ret(x-165*S,y-320*S,  65*S, 230*S, p);          // braços
    ret(x+100*S,y-320*S,  65*S, 230*S, p);
    ret(x-75*S, y-120*S,  60*S, 120*S, p);          // pernas
    ret(x+15*S, y-120*S,  60*S, 120*S, p);
    ret(x-28*S, y-380*S,  16*S,  10*S, l);          // olhos
    ret(x+12*S, y-380*S,  16*S,  10*S, l);
    tri(x-60*S,y-310*S, x+10*S,y-220*S, x-5*S,y-215*S, l);   // rachaduras
    tri(x+10*S,y-220*S, x+55*S,y-150*S, x-5*S,y-215*S, l);
}
static void serpente(float x,float base,float t) {
    float alt = suave(t*1.5f)*480*S;
    for (int i = 30; i >= 0; i--) {
        float k = i/30.0f;                          // 0 = cabeça
        float px = x + sinf(k*9 - t*10)*80*S;
        float py = base - alt*(1-k);
        circ(px, py, (38 - 26*k)*S, 0xFFE8FFFF, 0xE02878D0);
        if (i == 0) {
            circ(px-13*S, py-8*S, 6*S, 0xFF001830, 0xFF001830);
            circ(px+13*S, py-8*S, 6*S, 0xFF001830, 0xFF001830);
        }
    }
}
static void coruja(float x,float y,float t,float lado) {
    float e = suave(t*2 - 0.4f);
    float bate = sinf(t*18)*35*S;
    DWORD o = 0xF0FFC830, e2 = 0xF0B07810;
    for (int s = -1; s <= 1; s += 2)                // asas
        for (int i = 0; i < 4; i++)
            tri(x, y+i*14*S, x+s*(190-i*30)*S*e, y-(60-i*35)*S+bate, x, y+(30+i*14)*S, i&1?e2:o);
    circ(x, y+25*S, 45*S*e, o, e2);
    circ(x, y-25*S, 35*S*e, o, e2);
    circ(x-13*S, y-30*S, 10*S*e, 0xFFFFFFFF, 0xFFFFFFFF);
    circ(x+13*S, y-30*S, 10*S*e, 0xFFFFFFFF, 0xFFFFFFFF);
    circ(x-13*S+lado*3*S, y-30*S, 4*S*e, 0xFF000000, 0xFF000000);
    circ(x+13*S+lado*3*S, y-30*S, 4*S*e, 0xFF000000, 0xFF000000);
}

static void desenhar(float t) {
    D3DVIEWPORT9 vp;
    dev->GetViewport(&vp);
    float W = (float)vp.Width, H = (float)vp.Height;
    S = H/1000;
    A = t < 0.1f ? t*10 : t > 0.85f ? (1-t)/0.15f : 1;

    IDirect3DStateBlock9* sb;
    if (FAILED(dev->CreateStateBlock(D3DSBT_ALL, &sb))) return;
    dev->SetPixelShader(NULL);
    dev->SetVertexShader(NULL);
    dev->SetTexture(0, NULL);
    dev->SetFVF(D3DFVF_XYZRHW | D3DFVF_DIFFUSE);
    dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
    dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
    dev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    dev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    dev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    dev->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    dev->SetRenderState(D3DRS_ZENABLE, FALSE);
    dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    dev->SetRenderState(D3DRS_FOGENABLE, FALSE);
    dev->SetRenderState(D3DRS_LIGHTING, FALSE);
    dev->SetRenderState(D3DRS_STENCILENABLE, FALSE);
    dev->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);

    ret(0, 0, W, H, 0x60000814);                    // escurece a tela
    sol(W*0.5f, H*0.30f, t);
    golem(W*0.82f, H*0.90f, t);                     // direita
    serpente(W*0.18f, H*0.90f, t);                  // esquerda
    coruja(W*0.30f, H*0.16f, t,  1);                // em cima
    coruja(W*0.70f, H*0.16f, t, -1);
    if (t > 0.72f && t < 0.85f)                     // clarão final
        ret(0, 0, W, H, (DWORD((1-(t-0.72f)/0.13f)*200) << 24) | 0xFFFFFF);

    sb->Apply();
    sb->Release();
}

// Kill: ped morrendo cujo último dano veio de você (ou do seu veículo)
static void detectar() {
    char* eu = *(char**)0xB6F5F0;
    char* pool = *(char**)0xB74490;
    if (!eu || !pool) return;
    char* objs = *(char**)pool;
    BYTE* flags = *(BYTE**)(pool+4);
    int n = *(int*)(pool+8);
    char* carro = *(char**)(eu+0x58C);
    for (int i = 0; i < n && i < 1024; i++) {
        char* p = objs + i*0x7C4;
        if ((flags[i] & 0x80) || p == eu) { contado[i] = false; continue; }
        int estado = *(int*)(p+0x530);
        if (estado != 54 && estado != 55) { contado[i] = false; continue; }
        if (contado[i]) continue;
        contado[i] = true;
        char* autor = *(char**)(p+0x764);
        if (autor && (autor == eu || autor == carro)) inicio = GetTickCount();
    }
}

static HRESULT WINAPI hkEndScene(IDirect3DDevice9* d) {
    dev = d;
    detectar();
    if (GetAsyncKeyState(VK_F9) & 1) inicio = GetTickCount();
    if (inicio) {
        DWORD passou = GetTickCount() - inicio;
        if (passou >= DURACAO) inicio = 0;
        else desenhar(passou / (float)DURACAO);
    }
    return oEndScene(d);
}

static DWORD WINAPI iniciar(LPVOID) {
    IDirect3DDevice9* d;
    while (!(d = *(IDirect3DDevice9**)0xC97C28)) Sleep(100);
    Sleep(3000);                                    // deixa o SA-MP e outros mods carregarem
    void** vt = *(void***)d;
    DWORD antigo;
    VirtualProtect(&vt[42], sizeof(void*), PAGE_EXECUTE_READWRITE, &antigo);
    oEndScene = (EndScene_t)vt[42];
    vt[42] = (void*)hkEndScene;
    VirtualProtect(&vt[42], sizeof(void*), antigo, &antigo);
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD motivo, LPVOID) {
    if (motivo == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(h);
        CloseHandle(CreateThread(NULL, 0, iniciar, NULL, 0, NULL));
    }
    return TRUE;
}
