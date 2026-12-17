// Motores del asistente y los dos formatos que hablan: el de «chat
// completions», que usan casi todos, y el propio de Claude. Aquí solo se
// prepara lo que se manda y se entiende lo que llega; la conexión y la clave
// son cosa del navegador (core/asistente/conexion.cc).

import {t} from './comun.js';

export interface Preparado {
  id: string;
  nombre: string;
  url: string;
  // En este equipo: nada sale de él.
  local: boolean;
  // El modelo que se propone si está en la lista del servicio.
  modelo: string;
  // Dónde se consigue la clave, o el programa si es local.
  web: string;
  aviso?: string;
}

// El primero es el recomendado: sale marcado y con su aviso.
export const MOTORES: Preparado[] = [
  {
    id: 'ollama',
    nombre: 'Ollama',
    url: 'http://localhost:11434/v1',
    local: true,
    modelo: '',
    web: 'https://ollama.com/download',
  },
  {
    id: 'lmstudio',
    nombre: 'LM Studio',
    url: 'http://localhost:1234/v1',
    local: true,
    modelo: '',
    web: 'https://lmstudio.ai',
  },
  {
    id: 'gemini',
    nombre: 'Gemini (Google)',
    url: 'https://generativelanguage.googleapis.com/v1beta/openai',
    local: false,
    modelo: 'gemini-3.8-flash',
    web: 'https://aistudio.google.com/apikey',
    aviso: t(
        'Las condiciones de Google piden usar el plan de pago en el Espacio ' +
            'Económico Europeo, Suiza y el Reino Unido.',
        'Google’s terms require the paid plan in the European Economic Area, ' +
            'Switzerland and the United Kingdom.'),
  },
  {
    id: 'claude',
    nombre: 'Claude (Anthropic)',
    url: 'https://api.anthropic.com/v1',
    local: false,
    // El rápido: en el navegador se pregunta mucho y poco cada vez.
    modelo: 'claude-haiku-5-5',
    web: 'https://platform.claude.com/settings/keys',
  },
  {
    id: 'openai',
    nombre: 'OpenAI',
    url: 'https://api.openai.com/v1',
    local: false,
    modelo: '',
    web: 'https://platform.openai.com/api-keys',
  },
  {
    id: 'mistral',
    nombre: 'Mistral',
    url: 'https://api.mistral.ai/v1',
    local: false,
    modelo: 'mistral-small-latest',
    web: 'https://console.mistral.ai/api-keys',
  },
  {
    id: 'otro',
    nombre: t('Otro compatible', 'Other compatible'),
    url: '',
    local: false,
    modelo: '',
    web: '',
  },
];

export function esLocal(url: string): boolean {
  try {
    const host = new URL(url).hostname;
    return host === 'localhost' || host.endsWith('.localhost') ||
        host === '[::1]' || /^127\./.test(host);
  } catch {
    return false;
  }
}

// --- Conversación, igual para los dos formatos ---

export interface Llamada {
  id: string;
  nombre: string;
  // JSON, tal cual lo escribe el modelo.
  datos: string;
}

export type Mensaje = {
  rol: 'usuario',
  texto: string,
}|{
  rol: 'asistente',
  texto: string,
  llamadas: Llamada[],
  // Lo que contestó el servicio, para devolvérselo sin cambios: algunos
  // modelos lo exigen para seguir razonando.
  original: unknown,
}|{
  rol: 'resultados',
  resultados: Array<{id: string, texto: string}>,
};

export interface Herramienta {
  nombre: string;
  descripcion: string;
  parametros: Record<string, unknown>;
  obligatorios: string[];
}

function esquema(h: Herramienta) {
  return {
    type: 'object',
    properties: h.parametros,
    required: h.obligatorios,
    additionalProperties: false,
  };
}

export interface Formato {
  cuerpo(
      modelo: string, sistema: string, mensajes: Mensaje[],
      herramientas: Herramienta[]): string;
  lector(): Lector;
}

// Va juntando una respuesta según llega.
export abstract class Lector {
  texto = '';
  llamadas: Llamada[] = [];
  original: unknown = null;
  // Está razonando, sin texto todavía.
  pensando = false;
  error = '';
  // Se ha quedado a medias por llegar al máximo.
  cortada = false;
  // Lo que no son sucesos: el cuerpo de un error, normalmente.
  private resto_ = '';

  leer(lineas: string) {
    for (const linea of lineas.split('\n')) {
      if (linea.startsWith('data:')) {
        const datos = linea.slice(5).trim();
        if (datos && datos !== '[DONE]') {
          try {
            this.suceso(JSON.parse(datos));
          } catch {
            // Un suceso ilegible no estropea los demás.
          }
        }
      } else if (linea.trim() && !/^(event|id|retry)?:/.test(linea)) {
        this.resto_ += linea + '\n';
      }
    }
  }

  acabar() {
    if (!this.error && this.resto_.trim()) {
      this.error = mensajeDeError(this.resto_);
    }
    this.cerrar();
  }

  // eslint-disable-next-line @typescript-eslint/no-explicit-any
  protected abstract suceso(s: any): void;
  protected abstract cerrar(): void;
}

function mensajeDeError(cuerpo: string): string {
  try {
    let datos = JSON.parse(cuerpo);
    if (Array.isArray(datos)) {
      datos = datos[0];
    }
    const e = datos.error ?? datos;
    return String(e.message ?? e.detail ?? e).slice(0, 400);
  } catch {
    return cuerpo.trim().startsWith('<') ? '' : cuerpo.trim().slice(0, 300);
  }
}

// Algunos modelos locales escriben su razonamiento dentro del texto.
function sinPensar(texto: string): string {
  return texto.replace(/<think>[\s\S]*?(<\/think>|$)/g, '').trimStart();
}

// --- Chat completions ---

class LectorChat extends Lector {
  private crudo_ = '';
  // eslint-disable-next-line @typescript-eslint/no-explicit-any
  private partes_: any[] = [];

  // eslint-disable-next-line @typescript-eslint/no-explicit-any
  protected suceso(s: any) {
    if (s.error) {
      this.error = mensajeDeError(JSON.stringify(s));
      return;
    }
    const opcion = s.choices?.[0];
    if (!opcion) {
      return;
    }
    const delta = opcion.delta ?? opcion.message ?? {};
    if (typeof delta.content === 'string') {
      this.crudo_ += delta.content;
      this.texto = sinPensar(this.crudo_);
    }
    this.pensando = !this.texto;
    for (const parte of delta.tool_calls ?? []) {
      // Casi todos numeran las llamadas; si no, cada una llega entera.
      const i = parte.index ?? this.partes_.length;
      const llamada = this.partes_[i] ??= {
        id: '',
        type: 'function',
        function: {name: '', arguments: ''},
      };
      llamada.id ||= parte.id ?? '';
      llamada.function.name ||= parte.function?.name ?? '';
      llamada.function.arguments += parte.function?.arguments ?? '';
      if (parte.extra_content) {
        llamada.extra_content = parte.extra_content;
      }
    }
    if (opcion.finish_reason === 'length') {
      this.cortada = true;
    }
  }

  protected cerrar() {
    this.partes_ = this.partes_.filter(p => p && p.function.name);
    for (const p of this.partes_) {
      p.id ||= crypto.randomUUID();
      p.function.arguments ||= '{}';
    }
    this.llamadas = this.partes_.map(p => ({
      id: p.id,
      nombre: p.function.name,
      datos: p.function.arguments,
    }));
    this.original = {
      role: 'assistant',
      content: this.texto || (this.partes_.length ? null : ''),
      ...(this.partes_.length ? {tool_calls: this.partes_} : {}),
    };
  }
}

const CHAT: Formato = {
  cuerpo(modelo, sistema, mensajes, herramientas) {
    const lista: unknown[] = [{role: 'system', content: sistema}];
    for (const m of mensajes) {
      if (m.rol === 'usuario') {
        lista.push({role: 'user', content: m.texto});
      } else if (m.rol === 'asistente') {
        lista.push(m.original);
      } else {
        for (const r of m.resultados) {
          lista.push({role: 'tool', tool_call_id: r.id, content: r.texto});
        }
      }
    }
    return JSON.stringify({
      model: modelo,
      messages: lista,
      stream: true,
      ...(herramientas.length ? {
        tools: herramientas.map(h => ({
                                  type: 'function',
                                  function: {
                                    name: h.nombre,
                                    description: h.descripcion,
                                    parameters: esquema(h),
                                  },
                                })),
      } :
                                {}),
    });
  },
  lector: () => new LectorChat(),
};

// --- Claude ---

class LectorClaude extends Lector {
  // eslint-disable-next-line @typescript-eslint/no-explicit-any
  private bloques_: any[] = [];
  private json_: string[] = [];

  // eslint-disable-next-line @typescript-eslint/no-explicit-any
  protected suceso(s: any) {
    switch (s.type) {
      case 'content_block_start':
        this.bloques_[s.index] = {...s.content_block};
        this.json_[s.index] = '';
        break;
      case 'content_block_delta': {
        const bloque = this.bloques_[s.index];
        const d = s.delta;
        if (!bloque) {
          break;
        }
        if (d.type === 'text_delta') {
          bloque.text += d.text;
        } else if (d.type === 'input_json_delta') {
          this.json_[s.index] += d.partial_json;
        } else if (d.type === 'thinking_delta') {
          bloque.thinking += d.thinking;
        } else if (d.type === 'signature_delta') {
          bloque.signature = (bloque.signature ?? '') + d.signature;
        }
        break;
      }
      case 'message_delta':
        if (s.delta?.stop_reason === 'max_tokens') {
          this.cortada = true;
        } else if (s.delta?.stop_reason === 'refusal') {
          this.error = t(
              'El servicio no ha querido contestar a esto.',
              'The service declined to answer this.');
        }
        break;
      case 'error':
        this.error = mensajeDeError(JSON.stringify(s));
        break;
    }
    this.texto = this.bloques_.filter(b => b?.type === 'text')
                     .map(b => b.text)
                     .join('\n\n');
    this.pensando = !this.texto;
  }

  protected cerrar() {
    this.bloques_.forEach((bloque, i) => {
      if (bloque.type !== 'tool_use') {
        return;
      }
      const datos = this.json_[i] || '{}';
      this.llamadas.push({id: bloque.id, nombre: bloque.name, datos});
      try {
        bloque.input = JSON.parse(datos);
      } catch {
        bloque.input = {};
      }
    });
    this.original = {
      role: 'assistant',
      // No admite textos vacíos.
      content: this.bloques_.filter(b => b && (b.type !== 'text' || b.text)),
    };
  }
}

const CLAUDE: Formato = {
  cuerpo(modelo, sistema, mensajes, herramientas) {
    return JSON.stringify({
      model: modelo,
      max_tokens: 16000,
      stream: true,
      cache_control: {type: 'ephemeral'},
      system: sistema,
      messages: mensajes.map(m => {
        if (m.rol === 'usuario') {
          return {role: 'user', content: m.texto};
        }
        if (m.rol === 'asistente') {
          return m.original;
        }
        return {
          role: 'user',
          content: m.resultados.map(
              r => ({
                type: 'tool_result',
                tool_use_id: r.id,
                content: r.texto || '-',
              })),
        };
      }),
      ...(herramientas.length ? {
        tools: herramientas.map(h => ({
                                  name: h.nombre,
                                  description: h.descripcion,
                                  input_schema: esquema(h),
                                })),
      } :
                                {}),
    });
  },
  lector: () => new LectorClaude(),
};

export function formatoDe(url: string): Formato {
  try {
    return new URL(url).hostname === 'api.anthropic.com' ? CLAUDE : CHAT;
  } catch {
    return CHAT;
  }
}

// --- Modelos ---

// Los que no conversan.
const OTROS = new RegExp(
    'embed|whisper|tts|dall-e|image|moderation|audio|realtime|transcri|veo|' +
        'imagen|aqa|ocr|lyria|sora|babbage|davinci|robotics|computer-use',
    'i');

export function listaDeModelos(cuerpo: string): string[] {
  try {
    const datos = JSON.parse(cuerpo);
    const todos: string[] =
        (datos.data ?? datos.models ?? [])
            .map((m: {id?: string, name?: string}) => m.id ?? m.name ?? '')
            .map((id: string) => id.replace(/^models\//, ''));
    return [...new Set(todos)].filter(id => id && !OTROS.test(id));
  } catch {
    return [];
  }
}

export function errorDe(cuerpo: string): string {
  return mensajeDeError(cuerpo);
}
