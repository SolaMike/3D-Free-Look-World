#version 120

uniform vec3 lightPos;
uniform vec3 lightColor;
uniform vec3 ka;
uniform vec3 kd;
uniform vec3 ks;
uniform float s;

varying vec3 fragPos;
varying vec3 fragNor;

void main()
{
    // Normalize vectors
    vec3 n = normalize(fragNor);
    vec3 l = normalize(lightPos - fragPos);
    vec3 e = normalize(-fragPos); // camera is at origin in camera space
    vec3 h = normalize(l + e);

    // Ambient
    vec3 ambient = ka;

    // Diffuse
    vec3 diffuse = kd * max(0.0, dot(l, n));

    // Specular
    vec3 specular = ks * pow(max(0.0, dot(h, n)), s);

    // Final color with light color applied
    vec3 color = ambient + lightColor * (diffuse + specular);

    gl_FragColor = vec4(color, 1.0);
}