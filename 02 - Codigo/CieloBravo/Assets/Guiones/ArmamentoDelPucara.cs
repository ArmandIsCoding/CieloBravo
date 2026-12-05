using System.Collections.Generic;
using UnityEngine;
using UnityEngine.InputSystem;
using UnityEngine.SceneManagement;

[DefaultExecutionOrder(100)]
[RequireComponent(typeof(ControlDeVuelo))]
public sealed class ArmamentoDelPucara : MonoBehaviour
{
    [SerializeField] private Sprite imagenDisparo;
    [SerializeField] private Sprite imagenBomba;
    [SerializeField] private Sprite imagenImpacto;
    [SerializeField] private Transform modelo;

    private const float DuracionImpacto = 0.22f;
    private const float VelocidadDelDisparo = 17f;

    private enum Tipo { Disparo, Bomba, Impacto }

    private sealed class Efecto
    {
        public SpriteRenderer imagen;
        public Tipo tipo;
        public Vector2 velocidad;
        public float tiempoRestante;
    }

    private readonly List<Efecto> efectos = new List<Efecto>();
    private readonly List<RaycastHit2D> contactos = new List<RaycastHit2D>(4);
    private readonly ContactFilter2D filtro = new ContactFilter2D { useTriggers = true };
    private Transform contenedor;
    private Material material;
    private Camera camara;
    private ControlDeVuelo vuelo;
    private float proximoDisparo;
    private float proximaBomba;

    private void Awake()
    {
        camara = Camera.main;
        vuelo = GetComponent<ControlDeVuelo>();
        material = GetComponentInChildren<SpriteRenderer>().sharedMaterial;
        contenedor = new GameObject("Proyectiles e impactos").transform;
        SceneManager.MoveGameObjectToScene(contenedor.gameObject, gameObject.scene);
    }

    private void OnEnable()
    {
        vuelo.ChoqueConElSuelo += MostrarChoque;
    }

    private void LateUpdate()
    {
        float paso = Time.deltaTime;
        if (paso <= 0f)
            return;

        Keyboard teclado = Keyboard.current;
        if (teclado != null && vuelo.EnVuelo)
        {
            if (teclado.spaceKey.isPressed && Time.time >= proximoDisparo)
            {
                Lanzar(Tipo.Disparo);
                proximoDisparo = Time.time + 0.16f;
            }
            if (teclado.bKey.wasPressedThisFrame && Time.time >= proximaBomba)
            {
                Lanzar(Tipo.Bomba);
                proximaBomba = Time.time + 0.35f;
            }
        }

        // Los rivales se desplazan por transformación antes de esta consulta.
        if (efectos.Count != 0)
            Physics2D.SyncTransforms();

        foreach (Efecto efecto in efectos)
        {
            if (!efecto.imagen.gameObject.activeSelf)
                continue;

            if (efecto.tipo == Tipo.Impacto)
                AnimarImpacto(efecto, paso);
            else
                Avanzar(efecto, paso);
        }
    }

    private Efecto ObtenerEfecto()
    {
        foreach (Efecto efecto in efectos)
        {
            if (!efecto.imagen.gameObject.activeSelf)
                return efecto;
        }

        SpriteRenderer imagen = new GameObject().AddComponent<SpriteRenderer>();
        imagen.transform.SetParent(contenedor, false);
        imagen.sharedMaterial = material;
        imagen.sortingOrder = 8;
        Efecto nuevo = new Efecto { imagen = imagen };
        efectos.Add(nuevo);
        return nuevo;
    }

    private void Lanzar(Tipo tipo)
    {
        Efecto efecto = ObtenerEfecto();
        bool esBomba = tipo == Tipo.Bomba;
        SpriteRenderer imagen = efecto.imagen;
        imagen.gameObject.name = esBomba ? "Bomba" : "Disparo";
        imagen.sprite = esBomba ? imagenBomba : imagenDisparo;
        float dimension = esBomba ? imagen.sprite.bounds.size.y : imagen.sprite.bounds.size.x;
        imagen.transform.localScale = Vector3.one * (0.58f / dimension);
        if (esBomba)
        {
            imagen.transform.SetPositionAndRotation(modelo.TransformPoint(0f, -0.42f, 0f), Quaternion.identity);
            efecto.velocidad = vuelo.VelocidadDeVuelo + Vector2.down * 1.8f;
        }
        else
        {
            // La ráfaga toma el rumbo en la boca de salida. Cada disparo lo conserva en el mundo.
            imagen.transform.SetPositionAndRotation(modelo.TransformPoint(1.3f, -0.18f, 0f), transform.rotation);
            efecto.velocidad = vuelo.DireccionDeVuelo * VelocidadDelDisparo;
        }
        imagen.color = Color.white;
        efecto.tipo = tipo;
        imagen.gameObject.SetActive(true);
    }

    private void Avanzar(Efecto efecto, float paso)
    {
        Transform dibujo = efecto.imagen.transform;
        bool esBomba = efecto.tipo == Tipo.Bomba;
        if (esBomba)
        {
            efecto.velocidad.y -= 9f * paso;
            dibujo.up = -(Vector3)efecto.velocidad.normalized;
        }

        Vector2 inicio = dibujo.position;
        Vector2 fin = inicio + efecto.velocidad * paso;
        float radio = esBomba ? 0.13f : 0.055f;
        float suelo = TerraplenEnMovimiento.AlturaDelSuelo;
        bool tocaSuelo = fin.y - radio <= suelo;
        if (tocaSuelo && inicio.y - radio > suelo)
            fin = Vector2.Lerp(inicio, fin, (inicio.y - suelo - radio) / (inicio.y - fin.y));

        Vector2 tramo = fin - inicio;
        if (tramo.sqrMagnitude > 0f)
        {
            Physics2D.CircleCast(inicio, radio, tramo.normalized, filtro, contactos, tramo.magnitude);
            foreach (RaycastHit2D contacto in contactos)
            {
                EnemigoDePrueba enemigo = contacto.collider.GetComponentInParent<EnemigoDePrueba>();
                if (enemigo != null && enemigo.RecibirImpacto())
                {
                    MostrarImpacto(efecto, contacto.point);
                    return;
                }
            }
        }

        if (tocaSuelo)
        {
            MostrarImpacto(efecto, new Vector2(fin.x, suelo));
            return;
        }

        dibujo.position = fin;
        Vector3 pantalla = camara.WorldToViewportPoint(fin);
        if (!esBomba && (pantalla.x < -0.05f || pantalla.x > 1.05f || pantalla.y < -0.05f || pantalla.y > 1.05f))
            dibujo.gameObject.SetActive(false);
    }

    private void MostrarImpacto(Efecto efecto, Vector2 punto)
    {
        efecto.tipo = Tipo.Impacto;
        efecto.tiempoRestante = DuracionImpacto;
        SpriteRenderer imagen = efecto.imagen;
        imagen.gameObject.name = "Impacto";
        imagen.sprite = imagenImpacto;
        imagen.transform.SetPositionAndRotation(punto, Quaternion.identity);
        imagen.transform.localScale = Vector3.one * (0.88f / imagenImpacto.bounds.size.x);
    }

    private void MostrarChoque(Vector2 punto)
    {
        Efecto destello = ObtenerEfecto();
        MostrarImpacto(destello, punto);
        destello.imagen.color = Color.white;
        destello.imagen.transform.localScale *= 2.6f;
        destello.imagen.gameObject.SetActive(true);
    }

    private static void AnimarImpacto(Efecto efecto, float paso)
    {
        efecto.tiempoRestante -= paso;
        if (efecto.tiempoRestante <= 0f)
        {
            efecto.imagen.gameObject.SetActive(false);
            return;
        }
        efecto.imagen.color = new Color(1f, 1f, 1f, efecto.tiempoRestante / DuracionImpacto);
    }

    private void OnDisable()
    {
        vuelo.ChoqueConElSuelo -= MostrarChoque;
        foreach (Efecto efecto in efectos)
        {
            if (efecto.imagen != null)
                efecto.imagen.gameObject.SetActive(false);
        }
    }

    private void OnDestroy()
    {
        if (contenedor != null)
            Destroy(contenedor.gameObject);
    }
}
