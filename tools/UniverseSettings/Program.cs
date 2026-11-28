
using System.Text.Json;

record UniverseConfig(
    string Name,
    string Version,
    string Architecture,
    string Theme,
    string Desktop
);

string path = args.Length > 0
    ? args[0]
    : "config/universe.json";

if (!File.Exists(path))
{
    Console.Error.WriteLine("Configuration not found.");
    return 1;
}

try
{
    string json = await File.ReadAllTextAsync(path);

    var config = JsonSerializer.Deserialize<UniverseConfig>(
        json,
        new JsonSerializerOptions {
            PropertyNameCaseInsensitive = true
        }
    );

    if (config is null ||
        string.IsNullOrWhiteSpace(config.Name) ||
        string.IsNullOrWhiteSpace(config.Version) ||
        config.Architecture != "x86_64")
    {
        Console.Error.WriteLine("Invalid universeOS configuration.");
        return 1;
    }

    Console.WriteLine("==============================");
    Console.WriteLine("       UNIVERSEOS");
    Console.WriteLine("==============================");

    Console.WriteLine($"Version:      {config.Version}");
    Console.WriteLine($"Architecture: {config.Architecture}");
    Console.WriteLine($"Desktop:      {config.Desktop}");
    Console.WriteLine($"Theme:        {config.Theme}");
    Console.WriteLine("Configuration: VALID");

    return 0;
}
catch (JsonException)
{
    Console.Error.WriteLine("Malformed configuration JSON.");
    return 1;
}
