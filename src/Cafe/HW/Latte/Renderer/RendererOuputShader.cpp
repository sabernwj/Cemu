#include "Cafe/HW/Latte/Renderer/RendererOuputShader.h"
#include "Cafe/HW/Latte/Renderer/OpenGL/OpenGLRenderer.h"

const std::string RendererOutputShader::s_copy_shader_source =
R"(
void main()
{
	colorOut0 = vec4(texture(textureSrc, passUV).rgb,1.0);
}
)";

const std::string RendererOutputShader::s_bicubic_shader_source =
R"(
vec4 cubic(float x)
{
	float x2 = x * x;
	float x3 = x2 * x;
	vec4 w;
	w.x = -x3 + 3 * x2 - 3 * x + 1;
	w.y = 3 * x3 - 6 * x2 + 4;
	w.z = -3 * x3 + 3 * x2 + 3 * x + 1;
	w.w = x3;
	return w / 6.0;
}

vec4 bcFilter(vec2 uv, vec4 texelSize)
{
	vec2 pixel = uv*texelSize.zw - 0.5;
	vec2 pixelFrac = fract(pixel);
	vec2 pixelInt = pixel - pixelFrac;

	vec4 xcubic = cubic(pixelFrac.x);
	vec4 ycubic = cubic(pixelFrac.y);

	vec4 c = vec4(pixelInt.x - 0.5, pixelInt.x + 1.5, pixelInt.y - 0.5, pixelInt.y + 1.5);
	vec4 s = vec4(xcubic.x + xcubic.y, xcubic.z + xcubic.w, ycubic.x + ycubic.y, ycubic.z + ycubic.w);
	vec4 offset = c + vec4(xcubic.y, xcubic.w, ycubic.y, ycubic.w) / s;

	vec4 sample0 = texture(textureSrc, vec2(offset.x, offset.z) * texelSize.xy);
	vec4 sample1 = texture(textureSrc, vec2(offset.y, offset.z) * texelSize.xy);
	vec4 sample2 = texture(textureSrc, vec2(offset.x, offset.w) * texelSize.xy);
	vec4 sample3 = texture(textureSrc, vec2(offset.y, offset.w) * texelSize.xy);

	float sx = s.x / (s.x + s.y);
	float sy = s.z / (s.z + s.w);

	return mix(
		mix(sample3, sample2, sx),
		mix(sample1, sample0, sx), sy);
}

void main(){
	vec4 texelSize = vec4( 1.0 / textureSrcResolution.xy, textureSrcResolution.xy);
	colorOut0 = vec4(bcFilter(passUV, texelSize).rgb,1.0);
}
)";

const std::string RendererOutputShader::s_hermite_shader_source =
R"(
// https://www.shadertoy.com/view/MllSzX

vec3 CubicHermite (vec3 A, vec3 B, vec3 C, vec3 D, float t)
{
	float t2 = t*t;
    float t3 = t*t*t;
    vec3 a = -A/2.0 + (3.0*B)/2.0 - (3.0*C)/2.0 + D/2.0;
    vec3 b = A - (5.0*B)/2.0 + 2.0*C - D / 2.0;
    vec3 c = -A/2.0 + C/2.0;
   	vec3 d = B;
    
    return a*t3 + b*t2 + c*t + d;
}


vec3 BicubicHermiteTexture(vec2 uv, vec4 texelSize)
{
	vec2 pixel = uv*texelSize.zw + 0.5;
	vec2 frac = fract(pixel);	
    pixel = floor(pixel) / texelSize.zw - vec2(texelSize.xy/2.0);
	
	vec4 doubleSize = texelSize*2.0;

	vec3 C00 = texture(textureSrc, pixel + vec2(-texelSize.x ,-texelSize.y)).rgb;
    vec3 C10 = texture(textureSrc, pixel + vec2( 0.0        ,-texelSize.y)).rgb;
    vec3 C20 = texture(textureSrc, pixel + vec2( texelSize.x ,-texelSize.y)).rgb;
    vec3 C30 = texture(textureSrc, pixel + vec2( doubleSize.x,-texelSize.y)).rgb;
    
    vec3 C01 = texture(textureSrc, pixel + vec2(-texelSize.x , 0.0)).rgb;
    vec3 C11 = texture(textureSrc, pixel + vec2( 0.0        , 0.0)).rgb;
    vec3 C21 = texture(textureSrc, pixel + vec2( texelSize.x , 0.0)).rgb;
    vec3 C31 = texture(textureSrc, pixel + vec2( doubleSize.x, 0.0)).rgb;    
    
    vec3 C02 = texture(textureSrc, pixel + vec2(-texelSize.x , texelSize.y)).rgb;
    vec3 C12 = texture(textureSrc, pixel + vec2( 0.0        , texelSize.y)).rgb;
    vec3 C22 = texture(textureSrc, pixel + vec2( texelSize.x , texelSize.y)).rgb;
    vec3 C32 = texture(textureSrc, pixel + vec2( doubleSize.x, texelSize.y)).rgb;    
    
    vec3 C03 = texture(textureSrc, pixel + vec2(-texelSize.x , doubleSize.y)).rgb;
    vec3 C13 = texture(textureSrc, pixel + vec2( 0.0        , doubleSize.y)).rgb;
    vec3 C23 = texture(textureSrc, pixel + vec2( texelSize.x , doubleSize.y)).rgb;
    vec3 C33 = texture(textureSrc, pixel + vec2( doubleSize.x, doubleSize.y)).rgb;    
    
    vec3 CP0X = CubicHermite(C00, C10, C20, C30, frac.x);
    vec3 CP1X = CubicHermite(C01, C11, C21, C31, frac.x);
    vec3 CP2X = CubicHermite(C02, C12, C22, C32, frac.x);
    vec3 CP3X = CubicHermite(C03, C13, C23, C33, frac.x);
    
    return CubicHermite(CP0X, CP1X, CP2X, CP3X, frac.y);
}

void main(){
	vec4 texelSize = vec4( 1.0 / textureSrcResolution.xy, textureSrcResolution.xy);
	colorOut0 = vec4(BicubicHermiteTexture(passUV, texelSize), 1.0);
}
)";



const std::string RendererOutputShader::s_fsr_shader_source =

R"(

// AMD FidelityFX Super Resolution 1.0

// Copyright (c) 2021 Advanced Micro Devices, Inc. All rights reserved.

// Permission is hereby granted, free of charge, to any person obtaining a copy

// of this software and associated documentation files (the "Software"), to deal

// in the Software without restriction, including without limitation the rights

// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell

// copies of the Software, and to permit persons to whom the Software is

// furnished to do so, subject to the following conditions:

// The above copyright notice and this permission notice shall be included in

// all copies or substantial portions of the Software.



#define FSR_RCAS_LIMIT (0.25 - (1.0 / 16.0))



void FsrEasuCon(

    out vec4 con0,

    out vec4 con1,

    out vec4 con2,

    out vec4 con3,

    vec2 inputViewportInPixels,

    vec2 inputSizeInPixels,

    vec2 outputSizeInPixels)

{

    con0 = vec4(inputViewportInPixels.x / outputSizeInPixels.x,

                inputViewportInPixels.y / outputSizeInPixels.y,

                0.5 * inputViewportInPixels.x / outputSizeInPixels.x - 0.5,

                0.5 * inputViewportInPixels.y / outputSizeInPixels.y - 0.5);

    con1 = vec4(1.0 / inputSizeInPixels.x, 1.0 / inputSizeInPixels.y,

                1.0 / inputSizeInPixels.x, -1.0 / inputSizeInPixels.y);

    con2 = vec4(-1.0 / inputSizeInPixels.x, 2.0 / inputSizeInPixels.y,

                1.0 / inputSizeInPixels.x, 2.0 / inputSizeInPixels.y);

    con3 = vec4(0.0 / inputSizeInPixels.x, 4.0 / inputSizeInPixels.y,

                0.0, 0.0);

}



void FsrEasuTap(

    inout vec3 aC, inout float aW,

    vec2 off, vec2 dir, vec2 len,

    float lob, float clp, vec3 c)

{

    vec2 v = vec2(dot(off, dir), dot(off, vec2(-dir.y, dir.x)));

    v *= len;

    float d2 = min(dot(v, v), clp);

    float wB = 2.0 / 5.0 * d2 - 1.0;

    float wA = lob * d2 - 1.0;

    wB *= wB;

    wA *= wA;

    wB = 25.0 / 16.0 * wB + -(25.0 / 16.0 - 1.0);

    float w = wB * wA;

    aC += c * w;

    aW += w;

}



void FsrEasuSet(

    inout vec2 dir, inout float len,

    vec2 pp, bool biS, bool biT, bool biU, bool biV,

    float lA, float lB, float lC, float lD, float lE)

{

    float w = 0.0;

    if (biS) w = (1.0 - pp.x) * (1.0 - pp.y);

    if (biT) w =        pp.x  * (1.0 - pp.y);

    if (biU) w = (1.0 - pp.x) *        pp.y;

    if (biV) w =        pp.x  *        pp.y;



    float dc = lD - lC;

    float cb = lC - lB;

    float lenX = max(abs(dc), abs(cb));

    lenX = clamp(lenX * w, 0.0, 1.0);

    float dirX = lD - lB;

    dir.x += dirX * w;

    len += lenX;



    float ca = lC - lA;

    float ec = lE - lC;

    float lenY = max(abs(ca), abs(ec));

    lenY = clamp(lenY * w, 0.0, 1.0);

    float dirY = lE - lA;

    dir.y += dirY * w;

    len += lenY;

}



vec3 FsrEasuF(vec2 p, vec4 con0, vec4 con1, vec4 con2, vec4 con3)

{

    vec2 pp = p * con0.xy + con0.zw;

    vec2 fp = floor(pp);

    pp -= fp;



    vec2 p0 = fp * con1.xy + con1.zw;

    vec2 p1 = p0 + con2.xy;

    vec2 p2 = p0 + con2.zw;

    vec2 p3 = p0 + con3.xy;



    vec4 bczzR = textureGather(textureSrc, p0, 0);

    vec4 bczzG = textureGather(textureSrc, p0, 1);

    vec4 bczzB = textureGather(textureSrc, p0, 2);



    vec4 ijfeR = textureGather(textureSrc, p1, 0);

    vec4 ijfeG = textureGather(textureSrc, p1, 1);

    vec4 ijfeB = textureGather(textureSrc, p1, 2);



    vec4 klhgR = textureGather(textureSrc, p2, 0);

    vec4 klhgG = textureGather(textureSrc, p2, 1);

    vec4 klhgB = textureGather(textureSrc, p2, 2);



    vec4 zzonR = textureGather(textureSrc, p3, 0);

    vec4 zzonG = textureGather(textureSrc, p3, 1);

    vec4 zzonB = textureGather(textureSrc, p3, 2);



    float bL = bczzR.x * 0.5 + (bczzG.x * 0.5);

    float cL = bczzR.y * 0.5 + (bczzG.y * 0.5);

    float iL = ijfeR.x * 0.5 + (ijfeG.x * 0.5);

    float jL = ijfeR.y * 0.5 + (ijfeG.y * 0.5);

    float fL = ijfeR.z * 0.5 + (ijfeG.z * 0.5);

    float eL = ijfeR.w * 0.5 + (ijfeG.w * 0.5);

    float kL = klhgR.x * 0.5 + (klhgG.x * 0.5);

    float lL = klhgR.y * 0.5 + (klhgG.y * 0.5);

    float hL = klhgR.z * 0.5 + (klhgG.z * 0.5);

    float gL = klhgR.w * 0.5 + (klhgG.w * 0.5);

    float oL = zzonR.z * 0.5 + (zzonG.z * 0.5);

    float nL = zzonR.w * 0.5 + (zzonG.w * 0.5);



    vec2 dir = vec2(0.0);

    float len = 0.0;

    FsrEasuSet(dir, len, pp, true, false, false, false, bL, eL, fL, gL, jL);

    FsrEasuSet(dir, len, pp, false, true, false, false, cL, fL, gL, hL, kL);

    FsrEasuSet(dir, len, pp, false, false, true, false, fL, iL, jL, kL, nL);

    FsrEasuSet(dir, len, pp, false, false, false, true, gL, jL, kL, lL, oL);



    vec2 dir2 = dir * dir;

    float dirR = dir2.x + dir2.y;

    bool zro = dirR < (1.0 / 32768.0);

    dirR = inversesqrt(dirR);

    if (zro) dirR = 1.0;

    dir *= vec2(dirR);



    len = len * 0.5;

    len *= len;



    float stretch = dot(dir, dir) / (max(abs(dir.x), abs(dir.y)));



    vec2 len2 = vec2(1.0 + (stretch - 1.0) * len, 1.0 + -0.5 * len);



    float lob = 0.5 + (1.0 / 4.0 - 0.04) - 0.5 * len;

    float clp = 1.0 / lob;



    vec3 min4 = min(min(vec3(ijfeR.z, ijfeG.z, ijfeB.z),

                        vec3(klhgR.w, klhgG.w, klhgB.w)),

                    min(vec3(ijfeR.y, ijfeG.y, ijfeB.y),

                        vec3(klhgR.x, klhgG.x, klhgB.x)));

    vec3 max4 = max(max(vec3(ijfeR.z, ijfeG.z, ijfeB.z),

                        vec3(klhgR.w, klhgG.w, klhgB.w)),

                    max(vec3(ijfeR.y, ijfeG.y, ijfeB.y),

                        vec3(klhgR.x, klhgG.x, klhgB.x)));



    vec3 aC = vec3(0.0);

    float aW = 0.0;

    FsrEasuTap(aC, aW, vec2( 0.0, -1.0) - pp, dir, len2, lob, clp, vec3(bczzR.x, bczzG.x, bczzB.x));

    FsrEasuTap(aC, aW, vec2( 1.0, -1.0) - pp, dir, len2, lob, clp, vec3(bczzR.y, bczzG.y, bczzB.y));

    FsrEasuTap(aC, aW, vec2(-1.0,  1.0) - pp, dir, len2, lob, clp, vec3(ijfeR.x, ijfeG.x, ijfeB.x));

    FsrEasuTap(aC, aW, vec2( 0.0,  1.0) - pp, dir, len2, lob, clp, vec3(ijfeR.y, ijfeG.y, ijfeB.y));

    FsrEasuTap(aC, aW, vec2( 0.0,  0.0) - pp, dir, len2, lob, clp, vec3(ijfeR.z, ijfeG.z, ijfeB.z));

    FsrEasuTap(aC, aW, vec2(-1.0,  0.0) - pp, dir, len2, lob, clp, vec3(ijfeR.w, ijfeG.w, ijfeB.w));

    FsrEasuTap(aC, aW, vec2( 1.0,  1.0) - pp, dir, len2, lob, clp, vec3(klhgR.x, klhgG.x, klhgB.x));

    FsrEasuTap(aC, aW, vec2( 2.0,  1.0) - pp, dir, len2, lob, clp, vec3(klhgR.y, klhgG.y, klhgB.y));

    FsrEasuTap(aC, aW, vec2( 2.0,  0.0) - pp, dir, len2, lob, clp, vec3(klhgR.z, klhgG.z, klhgB.z));

    FsrEasuTap(aC, aW, vec2( 1.0,  0.0) - pp, dir, len2, lob, clp, vec3(klhgR.w, klhgG.w, klhgB.w));

    FsrEasuTap(aC, aW, vec2( 1.0,  2.0) - pp, dir, len2, lob, clp, vec3(zzonR.z, zzonG.z, zzonB.z));

    FsrEasuTap(aC, aW, vec2( 2.0,  2.0) - pp, dir, len2, lob, clp, vec3(zzonR.w, zzonG.w, zzonB.w));



    aC /= aW;

    return clamp(aC, min4, max4);

}



vec3 FsrRcasF(vec3 color, vec2 p, vec4 con0, vec4 con1, vec4 con2, vec4 con3)

{

    vec2 texelStep = vec2(1.0 / max(outputResolution.x, 1.0), 1.0 / max(outputResolution.y, 1.0));

    vec3 b = FsrEasuF(clamp(p + vec2(0.0, -texelStep.y), vec2(0.0), vec2(1.0)), con0, con1, con2, con3);

    vec3 d = FsrEasuF(clamp(p + vec2(-texelStep.x, 0.0), vec2(0.0), vec2(1.0)), con0, con1, con2, con3);

    vec3 e = color;

    vec3 f = FsrEasuF(clamp(p + vec2(texelStep.x, 0.0), vec2(0.0), vec2(1.0)), con0, con1, con2, con3);

    vec3 h = FsrEasuF(clamp(p + vec2(0.0, texelStep.y), vec2(0.0), vec2(1.0)), con0, con1, con2, con3);



    float bL = b.g * 0.5 + (b.r * 0.5 + b.b * 0.5) * 0.5;

    float dL = d.g * 0.5 + (d.r * 0.5 + d.b * 0.5) * 0.5;

    float eL = e.g * 0.5 + (e.r * 0.5 + e.b * 0.5) * 0.5;

    float fL = f.g * 0.5 + (f.r * 0.5 + f.b * 0.5) * 0.5;

    float hL = h.g * 0.5 + (h.r * 0.5 + h.b * 0.5) * 0.5;



    float nz = 0.25 * (bL + dL + fL + hL) - eL;

    nz = clamp(abs(nz) / (max(max(bL, dL), max(eL, max(fL, hL))) - min(min(bL, dL), min(eL, min(fL, hL)))),

               0.0, 1.0);

    nz = 1.0 - 0.5 * nz;



    vec3 mn4 = min(b, min(d, min(f, h)));

    vec3 mx4 = max(b, max(d, max(f, h)));



    vec2 peakC = vec2(1.0, -4.0);



    vec3 hitMin = mn4 / (4.0 * mx4);

    vec3 hitMax = (peakC.x - mx4) / (4.0 * mn4 + peakC.y);

    vec3 lobeRGB = max(-hitMin, hitMax);

    float lobe = max(-FSR_RCAS_LIMIT, min(max(lobeRGB.r, max(lobeRGB.g, lobeRGB.b)), 0.0)) * nz;



    return (lobe * (b + d + f + h) + e) / (4.0 * lobe + 1.0);

}



void main()

{

    vec4 con0, con1, con2, con3;

    FsrEasuCon(con0, con1, con2, con3,

               textureSrcResolution,

               nativeResolution,

               outputResolution);



    vec3 color = FsrEasuF(passUV, con0, con1, con2, con3);

    color = FsrRcasF(color, passUV, con0, con1, con2, con3);



    colorOut0 = vec4(color, 1.0);

}

)";



RendererOutputShader::RendererOutputShader(const std::string& vertex_source, const std::string& fragment_source)
{
	auto finalFragmentSrc = PrependFragmentPreamble(fragment_source);

	m_vertex_shader.reset(g_renderer->shader_create(RendererShader::ShaderType::kVertex, 0, 0, vertex_source, false, false));
	m_fragment_shader.reset(g_renderer->shader_create(RendererShader::ShaderType::kFragment, 0, 0, finalFragmentSrc, false, false));

	m_vertex_shader->PreponeCompilation(true);
	m_fragment_shader->PreponeCompilation(true);

	if (!m_vertex_shader->WaitForCompiled())
		throw std::exception();

	if(!m_fragment_shader->WaitForCompiled())
		throw std::exception();

	if (g_renderer->GetType() == RendererAPI::OpenGL)
	{
		m_uniformLocations[0].m_loc_textureSrcResolution = m_vertex_shader->GetUniformLocation("textureSrcResolution");
		m_uniformLocations[0].m_loc_nativeResolution = m_vertex_shader->GetUniformLocation("nativeResolution");
		m_uniformLocations[0].m_loc_outputResolution = m_vertex_shader->GetUniformLocation("outputResolution");

		m_uniformLocations[1].m_loc_textureSrcResolution = m_fragment_shader->GetUniformLocation("textureSrcResolution");
		m_uniformLocations[1].m_loc_nativeResolution = m_fragment_shader->GetUniformLocation("nativeResolution");
		m_uniformLocations[1].m_loc_outputResolution = m_fragment_shader->GetUniformLocation("outputResolution");
	}
}

void RendererOutputShader::SetUniformParameters(const LatteTextureView& texture_view, const Vector2i& output_res) const
{
	sint32 effectiveWidth, effectiveHeight;
	texture_view.baseTexture->GetEffectiveSize(effectiveWidth, effectiveHeight, 0);
	auto setUniforms = [&](RendererShader* shader, const UniformLocations& locations){
	  float res[2];
	  if (locations.m_loc_textureSrcResolution != -1)
	  {
		  res[0] = (float)effectiveWidth;
		  res[1] = (float)effectiveHeight;
		  shader->SetUniform2fv(locations.m_loc_textureSrcResolution, res, 1);
	  }

	  if (locations.m_loc_nativeResolution != -1)
	  {
		  res[0] = (float)texture_view.baseTexture->width;
		  res[1] = (float)texture_view.baseTexture->height;
		  shader->SetUniform2fv(locations.m_loc_nativeResolution, res, 1);
	  }

	  if (locations.m_loc_outputResolution != -1)
	  {
		  res[0] = (float)output_res.x;
		  res[1] = (float)output_res.y;
		  shader->SetUniform2fv(locations.m_loc_outputResolution, res, 1);
	  }
	};
	setUniforms(m_vertex_shader.get(), m_uniformLocations[0]);
	setUniforms(m_fragment_shader.get(), m_uniformLocations[1]);
}

RendererOutputShader* RendererOutputShader::s_copy_shader;
RendererOutputShader* RendererOutputShader::s_copy_shader_ud;

RendererOutputShader* RendererOutputShader::s_bicubic_shader;
RendererOutputShader* RendererOutputShader::s_bicubic_shader_ud;

RendererOutputShader* RendererOutputShader::s_hermit_shader;
RendererOutputShader* RendererOutputShader::s_hermit_shader_ud;

RendererOutputShader* RendererOutputShader::s_fsr_shader;
RendererOutputShader* RendererOutputShader::s_fsr_shader_ud;

std::string RendererOutputShader::GetOpenGlVertexSource(bool render_upside_down)
{
	// vertex shader
	std::ostringstream vertex_source;
		vertex_source <<
			R"(#version 420
layout(location = 0) smooth out vec2 passUV;

out gl_PerVertex 
{ 
   vec4 gl_Position; 
};

void main(){
	vec2 vPos;
	vec2 vUV;
	int vID = gl_VertexID;
)";

		if (render_upside_down)
		{
			vertex_source <<
				R"(	if( vID == 0 ) { vPos = vec2(1.0,1.0); vUV = vec2(1.0,0.0); }
	else if( vID == 1 ) { vPos = vec2(-1.0,1.0); vUV = vec2(0.0,0.0); }
	else if( vID == 2 ) { vPos = vec2(-1.0,-1.0); vUV = vec2(0.0,1.0); }
	else if( vID == 3 ) { vPos = vec2(-1.0,-1.0); vUV = vec2(0.0,1.0); }
	else if( vID == 4 ) { vPos = vec2(1.0,-1.0); vUV = vec2(1.0,1.0); }
	else if( vID == 5 ) { vPos = vec2(1.0,1.0); vUV = vec2(1.0,0.0); }
	)";
		}
		else
		{
			vertex_source <<
				R"(	if( vID == 0 ) { vPos = vec2(1.0,1.0); vUV = vec2(1.0,1.0); }
	else if( vID == 1 ) { vPos = vec2(-1.0,1.0); vUV = vec2(0.0,1.0); }
	else if( vID == 2 ) { vPos = vec2(-1.0,-1.0); vUV = vec2(0.0,0.0); }
	else if( vID == 3 ) { vPos = vec2(-1.0,-1.0); vUV = vec2(0.0,0.0); }
	else if( vID == 4 ) { vPos = vec2(1.0,-1.0); vUV = vec2(1.0,0.0); }
	else if( vID == 5 ) { vPos = vec2(1.0,1.0); vUV = vec2(1.0,1.0); }
	)";
		}

		vertex_source <<
			R"(	passUV = vUV;
	gl_Position = vec4(vPos, 0.0, 1.0);	
}
)";
		return vertex_source.str();
}

std::string RendererOutputShader::GetVulkanVertexSource(bool render_upside_down)
{
	// vertex shader
	std::ostringstream vertex_source;
		vertex_source <<
			R"(#version 450
layout(location = 0) out vec2 passUV;

out gl_PerVertex 
{ 
   vec4 gl_Position; 
};

void main(){
	vec2 vPos;
	vec2 vUV;
	int vID = gl_VertexIndex;
)";

		if (render_upside_down)
		{
			vertex_source <<
				R"(	if( vID == 0 ) { vPos = vec2(1.0,1.0); vUV = vec2(1.0,0.0); }
	else if( vID == 1 ) { vPos = vec2(-1.0,1.0); vUV = vec2(0.0,0.0); }
	else if( vID == 2 ) { vPos = vec2(-1.0,-1.0); vUV = vec2(0.0,1.0); }
	else if( vID == 3 ) { vPos = vec2(-1.0,-1.0); vUV = vec2(0.0,1.0); }
	else if( vID == 4 ) { vPos = vec2(1.0,-1.0); vUV = vec2(1.0,1.0); }
	else if( vID == 5 ) { vPos = vec2(1.0,1.0); vUV = vec2(1.0,0.0); }
	)";
		}
		else
		{
			vertex_source <<
				R"(	if( vID == 0 ) { vPos = vec2(1.0,1.0); vUV = vec2(1.0,1.0); }
	else if( vID == 1 ) { vPos = vec2(-1.0,1.0); vUV = vec2(0.0,1.0); }
	else if( vID == 2 ) { vPos = vec2(-1.0,-1.0); vUV = vec2(0.0,0.0); }
	else if( vID == 3 ) { vPos = vec2(-1.0,-1.0); vUV = vec2(0.0,0.0); }
	else if( vID == 4 ) { vPos = vec2(1.0,-1.0); vUV = vec2(1.0,0.0); }
	else if( vID == 5 ) { vPos = vec2(1.0,1.0); vUV = vec2(1.0,1.0); }
	)";
		}

		vertex_source <<
			R"(	passUV = vUV;
	gl_Position = vec4(vPos, 0.0, 1.0);	
}
)";
		return vertex_source.str();
}

std::string RendererOutputShader::PrependFragmentPreamble(const std::string& shaderSrc)
{
	return R"(#version 430
#ifdef VULKAN
layout(push_constant) uniform pc {
	vec2 textureSrcResolution;
	vec2 nativeResolution;
	vec2 outputResolution;
};
#else
uniform vec2 textureSrcResolution;
uniform vec2 nativeResolution;
uniform vec2 outputResolution;
#endif

layout(location = 0) smooth in vec2 passUV;
layout(binding = 0) uniform sampler2D textureSrc;
layout(location = 0) out vec4 colorOut0;
)" + shaderSrc;
}
void RendererOutputShader::InitializeStatic()
{
	std::string vertex_source, vertex_source_ud;
	// vertex shader
	if (g_renderer->GetType() == RendererAPI::OpenGL)
	{
		vertex_source = GetOpenGlVertexSource(false);
		vertex_source_ud = GetOpenGlVertexSource(true);
	}
	else
	{
		vertex_source = GetVulkanVertexSource(false);
		vertex_source_ud = GetVulkanVertexSource(true);
	}
	s_copy_shader = new RendererOutputShader(vertex_source, s_copy_shader_source);
	s_copy_shader_ud = new RendererOutputShader(vertex_source_ud, s_copy_shader_source);

	s_bicubic_shader = new RendererOutputShader(vertex_source, s_bicubic_shader_source);
	s_bicubic_shader_ud = new RendererOutputShader(vertex_source_ud, s_bicubic_shader_source);

	s_hermit_shader = new RendererOutputShader(vertex_source, s_hermite_shader_source);
	s_hermit_shader_ud = new RendererOutputShader(vertex_source_ud, s_hermite_shader_source);

	s_fsr_shader = new RendererOutputShader(vertex_source, s_fsr_shader_source);
	s_fsr_shader_ud = new RendererOutputShader(vertex_source_ud, s_fsr_shader_source);
}

void RendererOutputShader::ShutdownStatic()
{
	delete s_copy_shader;
	delete s_copy_shader_ud;

	delete s_bicubic_shader;
	delete s_bicubic_shader_ud;

	delete s_hermit_shader;
	delete s_hermit_shader_ud;

	delete s_fsr_shader;
	delete s_fsr_shader_ud;
}
