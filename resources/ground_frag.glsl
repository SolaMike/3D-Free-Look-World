#version 120
uniform sampler2D texture0;
uniform vec3 lightPos;
uniform vec3 lightColor;
uniform vec3 ka;
uniform vec3 ks;
uniform float s;
varying vec3 fragPos;
varying vec3 fragNor;
varying vec2 vTex;
void main()
{
    vec3 n = normalize(fragNor);
    vec3 l = normalize(lightPos - fragPos);
    vec3 e = normalize(-fragPos);
    vec3 h = normalize(l + e);

    // Use texture as kd
    vec3 kd = vec3(texture2D(texture0, vTex));

    vec3 ambient = ka;
    vec3 diffuse = kd * max(0.0, dot(l, n));
    vec3 specular = ks * pow(max(0.0, dot(h, n)), s);

    vec3 color = ambient + lightColor * (diffuse + specular);
    gl_FragColor = vec4(color, 1.0);
}