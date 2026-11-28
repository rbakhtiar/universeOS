using System;
using System.Collections.Generic;

namespace UniverseSettings
{
    class Program
    {
        static Dictionary<string, string> settings = new()
        {
            { "theme", "emerald" },
            { "desktop", "enabled" },
            { "animations", "enabled" },
            { "terminal", "enabled" }
        };

        static void Main()
        {
            Console.WriteLine("universeOS Settings");
            Console.WriteLine("-------------------");

            foreach (var setting in settings)
            {
                Console.WriteLine(
                    $"{setting.Key}: {setting.Value}"
                );
            }

            Console.WriteLine("\nAvailable settings:");

            foreach (var key in settings.Keys)
            {
                Console.WriteLine("- " + key);
            }
        }
    }
}
