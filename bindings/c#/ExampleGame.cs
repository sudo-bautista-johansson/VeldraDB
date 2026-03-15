using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using System.Threading;
using Veldra;

namespace VeldraDemo
{
    class GameEngine
    {
        private VeldraDB db;
        private bool isRunning = true;
        private Vector3 playerPos = new Vector3(0, 0, 0);

        public void Start()
        {
            Console.WriteLine("======================================");
            Console.WriteLine("🛡️  VELDRA RPG: THE TERMINAL EDITION  🛡️");
            Console.WriteLine("======================================");

            // 1. Inicializar la Base de Datos Embebida (Instántaneo en memoria)
            Console.WriteLine("[System] Booting VeldraDB Engine...");
            db = new VeldraDB();
            
            // 2. Limpiar estado anterior
            db.Query("DELETE FROM entities;");

            // 3. Spawnear al Jugador
            db.Query("SPAWN PREFAB 'player' WITH health = 100, tag = 'hero';");
            Console.WriteLine("[System] Player spawned at (0, 0, 0).");

            // 4. Spawnear 5 Goblins enemigos por el mapa
            Console.WriteLine("[System] Spawning enemies...");
            SpawnEnemy(1, 10.0f, 0.0f, 5.0f);
            SpawnEnemy(2, 15.0f, 0.0f, 2.0f);
            SpawnEnemy(3, 50.0f, 0.0f, 50.0f);  // Muy lejos
            SpawnEnemy(4, 5.0f, 0.0f, 5.0f);
            SpawnEnemy(5, 2.0f, 0.0f, 10.0f);

            // Iniciar el Loop del Juego
            GameLoop();
        }

        private void SpawnEnemy(int id, float x, float y, float z)
        {
            // Usando GQL para crear entidades nativas en el ECS de C++
            string query = string.Format("SPAWN PREFAB 'goblin' WITH id = {0}, pos_x = {1}, pos_y = {2}, pos_z = {3}, health = 50, tag = 'enemy';", id, x, y, z);
            db.Query(query);
            Console.WriteLine(string.Format("  -> Goblin {0} spawned at ({1}, {2}, {3})", id, x, y, z));
        }

        private void GameLoop()
        {
            Console.WriteLine("\n--- Game Started ---");
            Console.WriteLine("Command: [A]ttack Area  [M]ove  [Q]uit\n");

            while (isRunning)
            {
                Console.Write("Player" + playerPos.ToString() + " > ");
                var key = Console.ReadKey().Key;
                Console.WriteLine();

                switch (key)
                {
                    case ConsoleKey.A:
                        CastFireball();
                        break;
                    case ConsoleKey.M:
                        MovePlayer();
                        break;
                    case ConsoleKey.Q:
                        Console.WriteLine("[System] Saving world state...");
                        db.Query("SNAPSHOT TO 'autosave';");
                        db.Dispose();
                        isRunning = false;
                        break;
                    default:
                        Console.WriteLine("Invalid command.");
                        break;
                }
                
                Thread.Sleep(100); // Simular frame-time
            }
        }

        private void MovePlayer()
        {
            playerPos.x += 5.0f;
            playerPos.z += 5.0f;
            Console.WriteLine("* Player moved to " + playerPos.ToString() + ".");
            // Nota: En un juego real, aquí actualizarías la pos del jugador en VeldraDB con un UPDATE
        }

        private void CastFireball()
        {
            float explosionRadius = 25.0f;
            Console.WriteLine("\n🔥 Veldra Fireball Casted at " + playerPos.ToString() + " (Radius: " + explosionRadius + "m)!");

            // =================================================================
            // MAGIA VELDRADB: El Query Espacial (FIND NEAR)
            // Esto busca en C++ nativo instantáneamente sin hacer loops en C#
            // =================================================================
            string query = string.Format("FIND entities NEAR ({0}, {1}, {2}) WITHIN {3} WHERE tag = 'enemy';", playerPos.x, playerPos.y, playerPos.z, explosionRadius);
            
            Console.WriteLine("[VeldraDB Executing] -> " + query);
            
            // Simular el resultado devuelto pidiendo a la BD que aplique el daño
            // En la iteración actual de GQL el executor hace echo de la intención
            db.Query(query);
            
            // Actualizar masivamente la salud de los encontrados usando lógica GQL
            string damageQuery = string.Format("UPDATE entities SET health = health - 50 NEAR ({0}, {1}, {2}) WITHIN {3};", playerPos.x, playerPos.y, playerPos.z, explosionRadius);
            db.Query(damageQuery);

            Console.WriteLine("💥 Enemies hit took 50 damage!");

            // Limpieza ECS
            db.Query("DELETE FROM entities WHERE health <= 0;");
            Console.WriteLine("💀 Dead entities removed from memory.\n");
        }
    }

    // Estructura Helper (igual a de Unity)
    struct Vector3
    {
        public float x, y, z;
        public Vector3(float x, float y, float z) { this.x = x; this.y = y; this.z = z; }
        public override string ToString() {
            return "(" + x + ", " + y + ", " + z + ")";
        }
    }

    class Program
    {
        static void Main(string[] args)
        {
            var game = new GameEngine();
            game.Start();
        }
    }
}
